import sys
import time

import win32api
import win32event
import winerror
from selenium.common import NoSuchElementException
from selenium.webdriver.common.by import By

import myutil
from setting import Setting


def login_jingdong():
    for i in range(Setting.get().jingdong_account_count):
        print(f'第{i+1}个采集器登录')

        # 启动浏览器
        browser_name = 'jingdong' + str(i+1)
        print(f'启动浏览器{browser_name}')
        web_driver = myutil.start_browser(browser_name)

        # 打开京东首页
        print('打开京东首页')
        web_driver.get('https://www.jd.com')

        # 等待登录
        while True:
            print('等待登录')
            time.sleep(1)
            try:
                element = web_driver.find_element(By.ID, 'ttbar-login')
                class_name = element.get_attribute("class")
                if 'shortcut_userico' in class_name:
                    break
            except NoSuchElementException:
                pass
        print('已登录')
        myutil.close_browser(web_driver)
    print('完成')

def login_taobao():
    for i in range(Setting.get().taobao_account_count):
        print(f'第{i + 1}个采集器登录')

        # 启动浏览器
        browser_name = 'taobao' + str(i + 1)
        print(f'启动浏览器{browser_name}')
        web_driver = myutil.start_browser(browser_name)

        # 打开淘宝首页
        print('打开淘宝首页')
        web_driver.get('https://www.taobao.com')

        # 等待登录
        while True:
            print('等待登录')
            time.sleep(1)
            try:
                web_driver.find_element(By.CSS_SELECTOR, '.site-nav-login-info-nick')
                break
            except NoSuchElementException:
                pass
        print('已登录')
        myutil.close_browser(web_driver)
    print('完成')

def login_yaoshibang():
    for i in range(Setting.get().yaoshibang_account_count):
        print(f'第{i + 1}个采集器登录')

        # 启动浏览器
        browser_name = 'yaoshibang' + str(i + 1)
        print(f'启动浏览器{browser_name}')
        web_driver = myutil.start_browser(browser_name)

        # 打开药师帮首页
        print('打开药师帮首页')
        web_driver.get('https://dian2.ysbang.cn/#/home')

        # 等待登录
        while True:
            print('等待登录')
            time.sleep(1)
            try:
                web_driver.find_element(By.CSS_SELECTOR, '.logout')
                break
            except NoSuchElementException:
                pass
        print('已登录')
        myutil.close_browser(web_driver)
    print('完成')

if __name__ == '__main__':
    mutex_name = "YaoPin_Login_SingleInstance_Mutex"
    mutex = win32event.CreateMutex(None, False, mutex_name)
    if win32api.GetLastError() == winerror.ERROR_ALREADY_EXISTS:
        print("登录程序已在运行，请勿重复启动！")
        sys.exit(1)

    if sys.argv[1] == '1':
        # 京东平台
        login_jingdong()
    elif sys.argv[1] == '2':
        # 淘宝平台
        login_taobao()
    elif sys.argv[1] == '3':
        # 淘宝平台
        login_yaoshibang()