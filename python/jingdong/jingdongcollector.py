import json
import random
import time
from datetime import datetime

from selenium.common import NoSuchElementException
from selenium.webdriver import Keys
from selenium.webdriver.common.by import By

from collectorbase import CollectorBase
from jscodeutil import JsCodeUtil
from setting import Setting


# 输入产品名称，逐页采集产品信息
class JingDongCollector(CollectorBase):
    def __init__(self):
        super().__init__()

    def run(self):
        try:
            # 准备
            if not self.prepare():
                return False

            # 输入搜索关键词
            print(f'输入搜索关键词：{self.product_name}')
            ok = False
            for _ in range(Setting.get().wait_count_local):
                time.sleep(Setting.get().wait_seconds_per_time)
                try:
                    element = self.web_driver.find_element(By.ID, 'key')
                    element.send_keys(self.product_name+Keys.ENTER)
                    time.sleep(2)
                    ok = True
                    break
                except NoSuchElementException:
                    pass
            if not ok:
                print('输入搜索关键词失败')
                return False

            # 点击按价格排序按钮
            print('点击按价格排序按钮')
            ok = False
            for _ in range(10):
                time.sleep(1)
                # noinspection PyBroadException
                try:
                    # 根据图片判断是否已经从低到高
                    element = self.web_driver.find_element(By.XPATH,
                                        "//div[contains(@class, '_sort-tag-inner_') and contains(., '价格')]")
                    image_element = element.find_element(By.XPATH, './/img')
                    image_src = image_element.get_attribute("src")
                    if 'ddf53912cae6970e' in image_src:
                        ok = True
                        break

                    # 点下按钮
                    element.click()
                except Exception:
                    pass
            if not ok:
                print('点击按价格排序按钮失败，忽略继续采集')

            # 逐页采集
            page = 1
            last_time = datetime.now().timestamp() # 记录翻页的时间
            while True:
                print(f'采集第{page}页')
                if not self.collect_goods():
                    if Setting.get().enable_test:
                        time.sleep(1800)
                    return False

                # 测试时，只采集到第3页
                if Setting.get().enable_test and page >= 3:
                    print('开发测试，只采集到第3页')
                    return True

                # 等到翻页间隔超时，再翻页
                used_time = datetime.now().timestamp() - last_time
                wait_time = Setting.get().jingdong_interval - used_time
                if wait_time < 0:
                    wait_time = 0
                time.sleep(wait_time)

                # 翻到下一页
                page += 1
                ok = False
                for _ in range(3):
                    try:
                        element = self.web_driver.find_element(By.XPATH, f"//div[contains(@class, '_pagination_item_1jczn_29') and text()='{page}']")
                        self.web_driver.execute_script("arguments[0].click();", element)
                        last_time = datetime.now().timestamp()  # 记录翻页的时间
                        time.sleep(2)
                        ok = True
                    except NoSuchElementException:
                        time.sleep(1)
                        pass

                    if ok:
                        break

                    # 检查是否最后一页
                    try:
                        # 下一页按钮不可用
                        self.web_driver.find_element(By.CSS_SELECTOR,
                                                     "div._pagination_next_1jczn_8._disabled_1jczn_18")
                        print('已经是最后一页')
                        return True
                    except NoSuchElementException:
                        pass

                    try:
                        # 第一页都不存在，说明只有一页
                        self.web_driver.find_element(By.XPATH,
                           f"//div[contains(@class, '_pagination_item_1jczn_29') and text()='1']")
                    except NoSuchElementException:
                        print('只有一页')
                        return True
                if ok:
                    continue

                print('翻到下一页失败')
                return False
        except Exception as e:
            print(f'采集遇到问题：{e}')
            return False

    # 打开京东首页，等待登录
    def prepare(self):
        try:
            # 打开京东首页
            print('打开京东首页')
            self.web_driver.get('https://www.jd.com')

            # 检查是否登录
            print('检查是否登录')
            ok = False
            for _ in range(Setting.get().wait_count_network):
                time.sleep(Setting.get().wait_seconds_per_time)
                try:
                    element = self.web_driver.find_element(By.ID, 'ttbar-login')
                    class_name = element.get_attribute("class")
                    if 'shortcut_userico' in class_name:
                        ok = True
                        break
                except NoSuchElementException:
                    pass

            if not ok:
                # 检查是否未登录
                try:
                    element = self.web_driver.find_element(By.ID, 'ttbar-login')
                    class_name = element.get_attribute("class")
                    if 'login' in class_name:
                        self.need_login = True
                        print('需要重新登录京东网站')
                except NoSuchElementException:
                    pass
                return False
            print('已登录')
            return True
        except Exception as e:
            print(f'准备阶段遇到问题：{e}')
            return False

    # 采集当前页的商品信息
    def collect_goods(self):
        # 获取前半部分的商品信息
        print('获取前半部分的商品信息')
        ok = False
        last_part_count = 0
        for _ in range(Setting.get().load_timeout):
            time.sleep(1)
            try:
                result = self.web_driver.execute_script(JsCodeUtil.get_jingdong_goods_info)
                goods_list = json.loads(result)
                last_part_count = len(goods_list)
                if last_part_count > 0:
                    ok = True
                    break
            except Exception as e:
                print(f'获取前半部分的商品信息遇到问题：{e}')
                pass
        if not ok:
            print('获取前半部分的商品信息失败，加载超时')
            return False
        print(f'获取前半部分的商品信息, {last_part_count}个')

        # 模拟查看一行一行的商品
        print('模拟查看一行一行的商品')
        scroll_times = 12
        for _ in range(scroll_times):
            try:
                # 随机滚动步长
                scroll_step = random.randint(300, 800)

                # 使用JavaScript平滑滚动
                self.web_driver.execute_script(f"""
                    window.scrollBy({{
                        top: {scroll_step},
                        left: 0,
                        behavior: 'smooth'
                    }});
                """)

                # 模拟查看过程占总时长60%
                wait_time = Setting.get().jingdong_interval*0.6/scroll_times
                time.sleep(wait_time)
            except Exception as e:
                print(f"模拟查看一行一行的商品遇到问题: {str(e)}")
                break

        # 获取后半部分的商品信息
        print('获取后半部分的商品信息')
        ok = False
        goods_list = []
        for _ in range(Setting.get().load_timeout):
            time.sleep(1)
            try:
                result = self.web_driver.execute_script(JsCodeUtil.get_jingdong_goods_info)
                goods_list = json.loads(result)
                if len(goods_list) > last_part_count:
                    ok = True
                    break
            except Exception as e:
                print(f'获取后半部分的商品信息遇到问题：{e}')
                pass
        if not ok:
            print('获取后半部分的商品信息失败，加载超时，忽略继续')

        # 去重添加到结果列表中
        for goods in goods_list:
            found = False
            for product in self.products:
                if product['product_sku'] == goods['product_sku']:
                    found = True
                    break
            if not found:
                goods['product_link'] = f'https://item.jd.com/{goods["product_sku"]}.html'
                self.products.append(goods)

        print(f'采集当前页的商品信息完成, 总数：{len(self.products)}个')
        return True