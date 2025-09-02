import os
import socket
import sys
import threading
import time
from datetime import datetime

import win32api
import win32event
import winerror

import excelutil
import myutil
from backendhttpclient import BackendHttpClient
from browsermanager import BrowserManager
from extractspecific import ExtractSpecific
from jingdong.jingdongcollector import JingDongCollector
from jscodeutil import JsCodeUtil
from logutil import LogUtil
from platformutil import PlatformUtil
from setting import Setting
from taobao.taobaocollector import TaoBaoCollector
from taskmanager import TaskManager
from yaoshibang.yaoshibangcollector import YaoShiBangCollector


def collect_thread(collector_name_prefix, collector_index):
    collector_id = collector_name_prefix + '.' + collector_index
    print(f'采集器名字：{collector_id}')

    while True:
        # 获取任务
        result = TaskManager.get().get_task(collector_id)
        if result is None:
            print('没有采集任务或没有可用浏览器')
            time.sleep(60)
            continue

        task = result[0]
        browser_name = result[1]
        for _ in range(10):
            # 启动浏览器
            print(f'启动浏览器: {browser_name}')
            web_driver = myutil.start_browser(browser_name)
            if web_driver is None:
                time.sleep(60)
                continue

            if task['platform'] == 1:
                controller = JingDongCollector()
            elif task['platform'] == 2:
                controller = TaoBaoCollector()
            elif task['platform'] == 3:
                controller = YaoShiBangCollector()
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
                # 调整数据
                specific_extractor = ExtractSpecific()
                for product in controller.products:
                    product['task_id'] = task['id']
                    product['product_id'] = task['product_id']
                    product['platform'] = task['platform']
                    product['collect_time'] = int(datetime.now().timestamp())
                    product['product_specific'] = specific_extractor.get_specific(product['goods_title'])
                    product['box_count'] = ExtractSpecific.get_box_count(product['goods_title'])
                    product['product_name'] = task['product_name']
                    if len(product['coupon_price']) == 0:
                        product['coupon_price'] = product['product_price']
                    # 店铺名字会有乱码，去除掉
                    product['shop_name'] = ''.join(char for char in product['shop_name'] if char.isprintable())

                    # 价格调整成单盒价格
                    if len(product['box_count']) > 0:
                        # noinspection PyBroadException
                        try:
                            box_count = int(product['box_count'])
                            if len(product['product_price']) > 0:
                                product_price = str(round(float(product['product_price'])/box_count,2)).replace('.00', '')
                                product['product_price'] = product_price
                            if len(product['coupon_price']) > 0:
                                coupon_price = str(round(float(product['coupon_price']) / box_count, 2)).replace('.00','')
                                product['coupon_price'] = coupon_price
                        except Exception:
                            pass

                # 入库或保存到本地
                if Setting.get().save_mode == 0:
                    current_file_path = os.path.dirname(os.path.abspath(__file__))
                    save_path = os.path.join(current_file_path, 'data')
                    save_path = os.path.join(save_path, PlatformUtil.get().get_chn_name(task['platform']))
                    os.makedirs(save_path, exist_ok=True)
                    excel_file_name = task['product_name']+'_'+datetime.now().strftime('%Y%m%d')+'.xlsx'
                    excelutil.save_excel_file(save_path, excel_file_name, controller.products)
                else:
                    save_to_database(controller.products)

                # 完成任务
                TaskManager.get().finish_task(task['id'])
                break

def save_to_database(products):
    print('保存商品数据到数据库')
    begin = 0
    http_client = BackendHttpClient()
    while True:
        target_products = products[begin: begin + 20]
        if len(target_products) == 0:
            break

        success = False
        for _ in range(60):
            success, _ = http_client.create_goods(target_products)
            if success:
                break
            time.sleep(1)
        if not success:
            print('保存商品数据到数据库失败')
            break
        else:
            print(f'保存商品数据到数据库，进度：{begin+len(target_products)}/{len(products)}')
            begin += 20
    print('保存商品数据到数据库完成')

def main():
    # 加载JS代码
    JsCodeUtil.load_js_code()

    TaskManager.get().init()
    BrowserManager.get().init()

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
    mutex_name = "YaoPin_Collector_SingleInstance_Mutex"
    mutex = win32event.CreateMutex(None, False, mutex_name)
    if win32api.GetLastError() == winerror.ERROR_ALREADY_EXISTS:
        print("采集器已在运行，请勿重复启动！")
        sys.exit(1)

    LogUtil.enable()
    main()