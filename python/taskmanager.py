import json
import os
import threading
from datetime import datetime, timedelta


# 采集任务管理器
class TaskManager:
    __instance = None

    @staticmethod
    def get():
        if TaskManager.__instance is None:
            TaskManager.__instance = TaskManager()
        return TaskManager.__instance

    def __init__(self):
        # 锁
        self.lock = threading.Lock()

        # 任务
        self.task_list = []

    def __load(self):
        try:
            # 第一次加载下任务列表
            current_file_path = os.path.dirname(os.path.abspath(__file__))
            if len(self.task_list) == 0:
                task_file_path = os.path.join(current_file_path, r'data\任务列表.txt')
                if os.path.exists(task_file_path):
                    with open(task_file_path, 'r', encoding='utf-8') as file:
                        self.task_list = json.loads(file.read())

            # 加载设置
            config_file_path = os.path.join(current_file_path, r'configs\产品设置.txt')
            with open(config_file_path, 'r', encoding='utf-8') as file:
                for line in file:
                    # Remove newline characters and process each line
                    processed_line = line.strip()
                    if processed_line.find('#') == 0:
                        # 注释行忽略
                        continue
                    parts = processed_line.split('/')
                    if len(parts) != 4:
                        continue
                    task = {
                        'id': int(parts[0].strip()),
                        'product_name': parts[1].strip()
                    }
                    platform = parts[2].strip()
                    if platform == '京东':
                        task['platform'] = 1
                    elif platform == '淘宝':
                        task['platform'] = 2
                    else:
                        print(f'不支持平台: {platform}')
                        continue
                    time_parts = parts[3].strip().split(':')
                    task['day_collect_time'] = int(time_parts[0]) * 3600 + int(time_parts[1]) * 60
                    task['enable'] = True
                    task['collecting'] = False
                    task['begin_collect_time'] = 0
                    task['finish_collect_time'] = 0
                    task['collector_id'] = ''

                    # 如果已经存在，就先不更新，主要解决新增产品采集的问题
                    found = False
                    for item in self.task_list:
                        if item['id'] == task['id']:
                            found = True
                            break
                    if not found:
                        self.task_list.append(task)
        except Exception as e:
            print(f'加载采集任务遇到问题: {e}')

    def __save(self):
        try:
            current_file_path = os.path.dirname(os.path.abspath(__file__))
            task_file_path = os.path.join(current_file_path, r'data\任务列表.txt')
            with open(task_file_path, 'w', encoding='utf-8') as file:
                file.write(json.dumps(self.task_list, indent=4, ensure_ascii=False))
        except Exception as e:
            print(f'保存采集任务遇到问题: {e}')

    # 返回None，表示没有任务待采集
    def get_task(self, collector_id):
        with self.lock:
            # 重新加载产品设置
            self.__load()

            # 当前已经有分配采集任务，直接返回
            for task in self.task_list:
                if task['collecting'] and task['collector_id'] == collector_id:
                    return task

            now = int(datetime.now().timestamp())
            for task in self.task_list:
                if not task['enable'] or task['collecting']:
                    continue

                # 第一次采集，直接返回，非第一次采集，时间到返回
                can_assign = False
                if task['finish_collect_time'] == 0:
                    can_assign = True
                else:
                    finish_collect_time = datetime.fromtimestamp(task['finish_collect_time'])
                    next_collect_time = finish_collect_time + timedelta(days=1)
                    next_collect_time = next_collect_time.replace(hour=0, minute=0, second=0).timestamp()+task['day_collect_time']
                    if now >= next_collect_time:
                        can_assign = True

                if can_assign:
                    task['collecting'] = True
                    task['begin_collect_time'] = now
                    task['collector_id'] = collector_id
                    self.__save()
                    return task

            return None

    def finish_task(self, task_id):
        with self.lock:
            for task in self.task_list:
                if task['id'] == task_id:
                    task['collecting'] = False
                    task['finish_collect_time'] = int(datetime.now().timestamp())
                    self.__save()
                    break