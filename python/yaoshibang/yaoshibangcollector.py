import json
import re
import time
from datetime import datetime

from selenium.common import NoSuchElementException
from selenium.webdriver import Keys
from selenium.webdriver.common.by import By

from collectorbase import CollectorBase
from jscodeutil import JsCodeUtil
from setting import Setting


# 输入产品名称，逐页采集产品信息
class YaoShiBangCollector(CollectorBase):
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
                    element = self.web_driver.find_element(By.ID, 'searchKey')
                    element.send_keys(self.product_name+Keys.ENTER)
                    ok = True
                    time.sleep(2)
                    break
                except NoSuchElementException:
                    pass
            if not ok:
                print('输入搜索关键词失败')
                return False

            # 如果有引导提示，关闭它们
            while True:
                elements = self.web_driver.find_elements(By.XPATH,
                                                        "//button[.//span[contains(text(), '下一步') or contains(text(), '知道了')]]")
                buttons = []
                for element in elements:
                    if element.is_displayed():
                        buttons.append(element)
                if len(buttons) == 0:
                    break

                print('有引导提示，关闭它们')
                # noinspection PyBroadException
                try:
                    for button in buttons:
                        button.click()
                except Exception:
                    pass
                time.sleep(1)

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
                wait_time = Setting.get().yaoshibang_interval - used_time
                if wait_time < 0:
                    wait_time = 0
                time.sleep(wait_time)

                # 翻到下一页
                page += 1
                ok = False
                for _ in range(3):
                    try:
                        pagination_element = self.web_driver.find_element(By.CSS_SELECTOR, '.yy-pagination')
                        element = pagination_element.find_element(By.XPATH, f'.//button[text()="{page}"]')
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
                        # 获取总共页数，判断是否最后一页
                        total_pages_element = self.web_driver.find_element(By.CLASS_NAME, "pagination-amount")
                        total_pages = int(total_pages_element.text)  # 转换为整数
                        if page > total_pages:
                            print('已经是最后一页')
                            return True
                    except NoSuchElementException:
                        pass

                    try:
                        # 第一页都不存在，说明只有一页
                        pagination_element = self.web_driver.find_element(By.CSS_SELECTOR, '.yy-pagination')
                        pagination_element.find_element(By.XPATH, f'.//button[text()="1"]')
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

    # 打开药师帮首页，等待登录
    def prepare(self):
        try:
            # 打开药师帮首页
            print('打开药师帮首页')
            self.web_driver.get('https://dian2.ysbang.cn/#/home')

            # 检查是否登录
            print('检查是否登录')
            ok = False
            for _ in range(Setting.get().wait_count_network):
                time.sleep(Setting.get().wait_seconds_per_time)
                try:
                    self.web_driver.find_element(By.CSS_SELECTOR, '.logout')
                    ok = True
                    break
                except NoSuchElementException:
                    pass

            if not ok:
                # 检查是否未登录
                try:
                    self.web_driver.find_element(By.CSS_SELECTOR, '.login-input')
                    self.need_login = True
                    print('需要重新登录药师帮网站')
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
        # 获取商品信息
        print('获取商品信息')
        ok = False
        goods_list = []
        for _ in range(Setting.get().load_timeout):
            time.sleep(1)
            try:
                result = self.web_driver.execute_script(JsCodeUtil.get_yaoshibang_goods_info)
                goods_list = json.loads(result)
                if len(goods_list) > 0:
                    ok = True
                    break
            except Exception as e:
                print(f'获取商品信息：{e}')
                pass
        if not ok:
            print('获取商品信息，加载超时')
            return False

        # 去重添加到结果列表中
        for goods in goods_list:
            # 从产品链接提取产品编号
            match = re.search(r'wholesaleid=(\d+)', goods['product_link'])
            if not match:
                print(f'从产品链接提取产品编号失败，链接：{goods["product_link"]}')
                continue
            goods['product_sku'] = match.group(1)

            # 产品链接加上host
            goods['product_link'] = 'https://dian2.ysbang.cn' + goods['product_link']

            found = False
            for product in self.products:
                if product['product_sku'] == goods['product_sku']:
                    found = True
                    break
            if not found:
                self.products.append(goods)

        print(f'采集当前页的商品信息完成, 总数：{len(self.products)}个')
        return True