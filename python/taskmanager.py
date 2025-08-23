import json
import os
import threading
import uuid
from datetime import datetime, timedelta

from browsermanager import BrowserManager
from platformutil import PlatformUtil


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

        # 任务列表
        self.task_list = []

        # 正在采集的任务使用的浏览器, key: task id, value: browser name
        self.using_browser = {}

    # 为了提前单例实例化
    def init(self):
        pass

    def __load(self):
        try:
            # 第一次加载下任务列表
            current_file_path = os.path.dirname(os.path.abspath(__file__))
            if len(self.task_list) == 0:
                task_file_path = os.path.join(current_file_path, r'data\任务列表.txt')
                if os.path.exists(task_file_path):
                    with open(task_file_path, 'r', encoding='utf-8') as file:
                        self.task_list = json.loads(file.read())

            # 加载产品设置
            product_list = []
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
                    product = {
                        'product_name': parts[0].strip()
                    }

                    time_parts = parts[2].strip().split(':')
                    product['day_collect_time'] = int(time_parts[0]) * 3600 + int(time_parts[1]) * 60

                    platforms = parts[1].strip().split(' ')
                    for platform in platforms:
                        platform_value = PlatformUtil.get().get_value(platform)
                        if platform_value > 0:
                            product['platform'] = platform_value
                            product_list.append(json.loads(json.dumps(product)))
                        else:
                            print(f'不支持平台: {platform}')
                            continue

            # 更新任务列表，找不到对应产品去除，找到产品更新配置
            new_task_list = []
            for task in self.task_list:
                # 正在采集的任务，不能去除
                if task['collecting']:
                    new_task_list.append(task)
                    continue

                for product in product_list:
                    if task['product_name'] == product['product_name'] and task['platform'] == product['platform']:
                        task['day_collect_time'] = product['day_collect_time']
                        new_task_list.append(task)
                        break
            self.task_list = new_task_list

            # 新增产品，添加一个新任务
            for product in product_list:
                found = False
                for task in self.task_list:
                    if task['product_name'] == product['product_name'] and task['platform'] == product['platform']:
                        found = True
                        break

                if not found:
                    task = product
                    task['id'] = str(uuid.uuid4())
                    task['collecting'] = False
                    task['begin_collect_time'] = 0
                    task['finish_collect_time'] = 0
                    task['collector_id'] = ''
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

    # 返回None，表示没有任务待采集，否则返回 （task, browser name）
    def get_task(self, collector_id):
        with self.lock:
            # 重新加载产品设置
            self.__load()

            # 当前已经有分配采集任务，直接返回
            for task in self.task_list:
                if task['collecting'] and task['collector_id'] == collector_id:
                    if task['id'] in self.using_browser:
                        browser_name = self.using_browser[task['id']]
                    else:
                        browser_name = BrowserManager.get().get_browser(task['platform'])
                    if len(browser_name) == 0:
                        print('没有可用浏览器')
                        return None
                    else:
                        self.using_browser[task['id']] = browser_name
                        return task, browser_name

            now = int(datetime.now().timestamp())
            for task in self.task_list:
                if task['collecting']:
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
                    browser_name = BrowserManager.get().get_browser(task['platform'])
                    if len(browser_name) == 0:
                        continue

                    task['collecting'] = True
                    task['begin_collect_time'] = now
                    task['collector_id'] = collector_id
                    self.__save()

                    self.using_browser[task['id']] = browser_name
                    return task, browser_name

            return None

    def finish_task(self, task_id):
        with self.lock:
            for task in self.task_list:
                if task['id'] == task_id:
                    task['collecting'] = False
                    task['finish_collect_time'] = int(datetime.now().timestamp())
                    self.__save()

                    if task_id in self.using_browser:
                        BrowserManager.get().release_browser(self.using_browser[task_id])
                        del self.using_browser[task_id]
                    break