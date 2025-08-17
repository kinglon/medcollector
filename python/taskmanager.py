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

    def load(self):
        current_file_path = os.path.dirname(os.path.abspath(__file__))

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
                if len(parts) != 3:
                    continue
                task = {'product_name': parts[0].strip()}
                platform = parts[1].strip()
                if platform == '京东':
                    task['platform'] = 1
                elif platform == '淘宝':
                    task['platform'] = 2
                else:
                    print(f'不支持平台: {platform}')
                    continue
                time_parts = parts[2].strip().split(':')
                task['day_collect_time'] = int(time_parts[0]) * 3600 + int(time_parts[1]) * 60
                task['id'] = len(self.task_list) + 1
                task['enable'] = True
                task['collecting'] = False
                task['begin_collect_time'] = 0
                task['finish_collect_time'] = 0
                task['collector_id'] = ''
                self.task_list.append(task)

    # 返回None，表示没有任务待采集
    def get_task(self, collector_id):
        with self.lock:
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
                    return task

            return None

    def finish_task(self, task_id):
        with self.lock:
            for task in self.task_list:
                if task['id'] == task_id:
                    task['collecting'] = False
                    task['finish_collect_time'] = int(datetime.now().timestamp())
                    break