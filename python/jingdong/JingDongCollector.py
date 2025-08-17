import json
import random
import time

from selenium.common import NoSuchElementException, ElementNotInteractableException, ElementClickInterceptedException
from selenium.webdriver import Keys
from selenium.webdriver.common.by import By

from collectorbase import CollectorBase
from jscodeutil import JsCodeUtil
from setting import Setting


# 输入产品名称，逐页采集产品信息
class JingDongCollector(CollectorBase):
    def __init__(self):
        super().__init__()

        self.web_driver = None

        # 标志是否需要登录
        self.need_login = False

    def run(self):
        try:
            # 准备
            if not self.prepare():
                return False

            # 输入搜索关键词
            print('输入搜索关键词')
            ok = False
            for _ in range(Setting.get().wait_count_local):
                time.sleep(Setting.get().wait_seconds_per_time)
                try:
                    element = self.web_driver.find_element(By.ID, 'key')
                    element.send_keys(self.product_name+Keys.ENTER)
                    ok = True
                    break
                except NoSuchElementException:
                    pass
            if not ok:
                print('输入搜索关键词失败')
                return False

            # 逐页采集
            page = 1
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

                time.sleep(random.randint(5, Setting.get().jingdong_interval))

                # 翻到下一页
                page += 1
                ok = False
                for _ in range(3):
                    try:
                        element = self.web_driver.find_element(By.XPATH, f"//div[contains(@class, '_pagination_item_1jczn_29') and text()='{page}']")
                        element.click()
                        time.sleep(2)
                        ok = True
                    except (NoSuchElementException, ElementNotInteractableException, ElementClickInterceptedException):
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

        # 滚动到页码区，加载后半部分的商品信息
        print('获取后半部分的商品信息')
        try:
            # 定位分页容器元素
            pagination = None
            for _ in range(Setting.get().wait_count_network):
                time.sleep(Setting.get().wait_seconds_per_time)
                try:
                    pagination = self.web_driver.find_element(By.CLASS_NAME, "_pagiContainer_f6icl_16")
                    break
                except NoSuchElementException:
                    pass
            if pagination is None:
                print('定位分页容器元素，失败')
                return False

            # 用 JavaScript 滚动到该元素
            self.web_driver.execute_script("arguments[0].scrollIntoView();", pagination)
            time.sleep(2)
        except Exception as e:
            print(f'滚动到页码区遇到问题：{e}')
            return False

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
                self.products.append(goods)

        print(f'采集当前页的商品信息完成, 总数：{len(self.products)}个')
        return True