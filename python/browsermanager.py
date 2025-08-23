import threading

from platformutil import JINGDONG_PLATFORM_VALUE, PlatformUtil, TAOBAO_PLATFORM_VALUE, YAOSHIBANG_PLATFORM_VALUE
from setting import Setting


class BrowserItem:
    def __init__(self, platform_value, browser_name):
        # 平台值
        self.platform_value = platform_value

        # 浏览器名字
        self.browser_name = browser_name

        # 标志是否使用
        self.using = False

# 浏览器管理器
class BrowserManager:
    __instance = None

    @staticmethod
    def get():
        if BrowserManager.__instance is None:
            BrowserManager.__instance = BrowserManager()
        return BrowserManager.__instance

    def __init__(self):
        # 锁
        self.lock = threading.Lock()

        # 浏览器列表，key平台，value浏览器
        self.browser_list = []

    def init(self):
        for i in range(Setting.get().jingdong_account_count):
            self.browser_list.append(BrowserItem(JINGDONG_PLATFORM_VALUE,
                                     PlatformUtil.get().get_eng_name(JINGDONG_PLATFORM_VALUE)+str(i+1)))
        for i in range(Setting.get().taobao_account_count):
            self.browser_list.append(BrowserItem(TAOBAO_PLATFORM_VALUE,
                                     PlatformUtil.get().get_eng_name(TAOBAO_PLATFORM_VALUE)+str(i+1)))
        for i in range(Setting.get().yaoshibang_account_count):
            self.browser_list.append(BrowserItem(YAOSHIBANG_PLATFORM_VALUE,
                                     PlatformUtil.get().get_eng_name(YAOSHIBANG_PLATFORM_VALUE)+str(i+1)))

    # 获取一个浏览器，返回空串表示没有浏览器可用
    def get_browser(self, platform_value):
        with self.lock:
            for browser in self.browser_list:
                if browser.platform_value == platform_value and not browser.using:
                    browser.using = True
                    return browser.browser_name
            return ''

    # 释放浏览器
    def release_browser(self, browser_name):
        with self.lock:
            for browser in self.browser_list:
                if browser.browser_name == browser_name:
                    browser.using = False
                    break


