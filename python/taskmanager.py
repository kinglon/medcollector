import json
import os
import threading
import uuid
from datetime import datetime, timedelta

import win32event

from browsermanager import BrowserManager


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

        # 命名互斥体，与主程序互斥访问product.json文件
        self.mutex = win32event.CreateMutex(None, False, 'Global\\YaoPin_Product_Mutex')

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
            product_list = self.__load_product()

            # 更新任务列表，找不到对应产品去除，找到产品更新配置
            new_task_list = []
            for task in self.task_list:
                # 正在采集的任务，不能去除
                if task['collecting']:
                    new_task_list.append(task)
                    continue

                for product in product_list:
                    if task['product_name'] == product['name'] and task['platform'] == product['platform']['id']:
                        task['day_collect_time'] = product['platform']['day_collect_time']
                        new_task_list.append(task)
                        break
            self.task_list = new_task_list

            # 新增产品，添加一个新任务
            for product in product_list:
                found = False
                for task in self.task_list:
                    if task['product_name'] == product['name'] and task['platform'] == product['platform']['id']:
                        found = True
                        break

                if not found:
                    task = {
                        'id': str(uuid.uuid4()),
                        'product_id': product['id'],
                        'product_name': product['name'],
                        'platform': product['platform']['id'],
                        'day_collect_time': product['platform']['day_collect_time'],
                        'collecting': False,
                        'begin_collect_time': 0,
                        'finish_collect_time': 0,
                        'collector_id': ''
                    }
                    self.task_list.append(task)
        except Exception as e:
            print(f'加载采集任务遇到问题: {e}')

    def __load_product(self):
        product_list = []
        current_file_path = os.path.dirname(os.path.abspath(__file__))
        config_file_path = os.path.join(current_file_path, r'configs\product.json')
        if not os.path.exists(config_file_path):
            return product_list

        try:
            win32event.WaitForSingleObject(self.mutex, 5000)
            with open(config_file_path, 'r', encoding='utf-8') as file:
                products = json.loads(file.read())
                for product in products:
                    for platform in product['platform']:
                        product_copy = json.loads(json.dumps(product))
                        product_copy['platform'] = json.loads(json.dumps(platform))
                        if product_copy['platform']['enable']:
                            product_list.append(product_copy)
        except Exception as e:
            print(f'加载产品设置遇到问题: {e}')
        finally:
            win32event.ReleaseMutex(self.mutex)
        return product_list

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

                    # 采集完成时间更新到产品设置文件
                    self.__update_product_collect_time(task['product_name'], task['platform'])

                    break

    def __update_product_collect_time(self, product_name, platform_value):
        current_file_path = os.path.dirname(os.path.abspath(__file__))
        config_file_path = os.path.join(current_file_path, r'configs\product.json')
        if not os.path.exists(config_file_path):
            return

        try:
            win32event.WaitForSingleObject(self.mutex, 5000)
            with open(config_file_path, 'r', encoding='utf-8') as file:
                products = json.loads(file.read())
                for product in products:
                    ok = False
                    for platform in product['platform']:
                        if product['name'] == product_name and platform['id'] == platform_value:
                            platform['finish_collect_time'] = int(datetime.now().timestamp())
                            ok = True
                            break
                    if ok:
                        break
            with open(config_file_path, 'w', encoding='utf-8') as file:
                file.write(json.dumps(products, indent=4))
        except Exception as e:
            print(f'更新产品采集完成时间遇到问题: {e}')
        finally:
            win32event.ReleaseMutex(self.mutex)
