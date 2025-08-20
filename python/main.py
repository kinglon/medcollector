import os
import socket
import threading
import time
from datetime import datetime

import excelutil
import myutil
from extractspecific import ExtractSpecific
from jingdong.JingDongCollector import JingDongCollector
from jscodeutil import JsCodeUtil
from logutil import LogUtil
from setting import Setting
from taobao.TaoBaoCollector import TaoBaoCollector
from taskmanager import TaskManager

def collect_thread(collector_name_prefix, collector_index):
    collector_id = collector_name_prefix + '.' + collector_index
    print(f'采集器名字：{collector_id}')

    while True:
        # 获取任务
        task = TaskManager.get().get_task(collector_id)
        if task is None:
            print('没有采集任务')
            time.sleep(60)
            continue

        for _ in range(10):
            # 启动浏览器
            print('启动浏览器')
            if task['platform'] == 1:
                browser_name = 'jingdong' + collector_index
            elif task['platform'] == 2:
                browser_name = 'taobao' + collector_index
            else:
                print(f'不支持平台：{task["platform"]}')
                return

            web_driver = myutil.start_browser(browser_name)
            if web_driver is None:
                time.sleep(60)
                continue

            if task['platform'] == 1:
                controller = JingDongCollector()
            elif task['platform'] == 2:
                controller = TaoBaoCollector()
            else:
                print(f'不支持平台：{task["platform"]}')
                return

            # 采集
            controller.web_driver = web_driver
            controller.product_name = task['product_name']
            success = controller.run()
            if not success:
                if controller.need_login:
                    print(f'{browser_name}需要重新登录，等待5分钟')
                    time.sleep(300)
                elif Setting.get().enable_test:
                    print('开发测试，等待30分钟')
                    time.sleep(1800)

            # 关闭浏览器
            myutil.close_browser(web_driver)

            # 采集成功，保存数据
            if success:
                # 保存数据
                specific_extractor = ExtractSpecific()
                for product in controller.products:
                    product['task_id'] = task['id']
                    product['platform'] = task['platform']
                    product['collect_time'] = int(datetime.now().timestamp())
                    product['product_specific'] = specific_extractor.get_specific(product['product_name'])

                current_file_path = os.path.dirname(os.path.abspath(__file__))
                save_path = os.path.join(current_file_path, 'data')
                if task['platform'] == 1:
                    save_path = os.path.join(save_path, '京东')
                elif task['platform'] == 2:
                    save_path = os.path.join(save_path, '淘宝')
                os.makedirs(save_path, exist_ok=True)
                excel_file_name = task['product_name']+'_'+datetime.now().strftime('%Y%m%d')+'.xlsx'
                excelutil.save_excel_file(save_path, excel_file_name, controller.products)

                # 完成任务
                TaskManager.get().finish_task(task['id'])
                break

def main():
    # 加载JS代码
    JsCodeUtil.load_js_code()

    # 获取本机IP作为采集器名字前缀
    collector_name_prefix = ''
    hostname = socket.gethostname()
    for addr in socket.getaddrinfo(hostname, None):
        if addr[0] != socket.AF_INET:
            continue
        ip = addr[4][0]
        if not ip.startswith('127.'):
            collector_name_prefix = ip
            break
    if len(collector_name_prefix) == 0:
        print('获取本机IP作为采集器名字前缀，失败')
        return
    print(f'采集器名字前缀：{collector_name_prefix}')

    # 开启多个采集器
    for i in range(Setting.get().collector_count):
        t = threading.Thread(target=collect_thread, args=(collector_name_prefix, str(i+1)))
        t.start()

    # 永久不退出
    while True:
        time.sleep(60)

if __name__ == '__main__':
    LogUtil.enable()
    main()