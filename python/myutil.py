import os
import time
from datetime import datetime

import undetected_chromedriver as uc
from selenium import webdriver
from selenium.webdriver.chrome.options import Options
from selenium.webdriver.chrome.service import Service


def my_play_sound(sound, block=True):
    from ctypes import c_buffer, windll

    def win_command(command):
        buf_len = 600
        buf = c_buffer(buf_len)
        error_code = int(
            windll.winmm.mciSendStringW(command, buf, buf_len - 1, 0))  # use widestring version of the function
        if error_code:
            error_buffer = c_buffer(buf_len)
            windll.winmm.mciGetErrorStringW(error_code, error_buffer,
                                            buf_len - 1)  # use widestring version of the function
            exception_message = ('\n    Error ' + str(error_code) + ' for command:'
                                                                  '\n        ' + command +
                                '\n    ' + error_buffer.raw.decode('utf-16').rstrip('\0'))
            print(exception_message)
            raise RuntimeError(exception_message)
        return buf.value

    if '\\' in sound:
        sound = '"' + sound + '"'

    try:
        win_command(u'open {}'.format(sound))
        win_command(u'play {}{}'.format(sound, ' wait' if block else ''))
    finally:
        try:
            win_command(u'close {}'.format(sound))
        except Exception as e:
            print('Failed to close the file: {}, error: {}'.format(sound, e))
            # If it fails, there's nothing more that can be done...
            pass

# 报警, seconds报警秒数
def report_warning(seconds):
    print('呼叫人工介入，等待{}秒'.format(seconds))
    current_file_path = os.path.dirname(os.path.abspath(__file__))
    warning_file = os.path.join(current_file_path, 'configs', 'warning.mp3')
    if not os.path.exists(warning_file):
        time.sleep(seconds)
        return

    end = datetime.now().timestamp() + seconds
    while datetime.now().timestamp() < end:
        try:
            my_play_sound(warning_file)
        except Exception as e:
            print(f'播放报警声音，遇到问题：{e}')
            time.sleep(seconds)
            return


def start_browser(browser_name, headless=False, use_uc=False):
    try:
        script_path = os.path.split(os.path.abspath(__file__))[0]
        user_data_path = os.path.join(script_path, 'driver', 'browsers', browser_name)
        os.makedirs(user_data_path, exist_ok=True)

        chrome_options = Options()
        if headless:
            chrome_options.add_argument('--headless=new')
            chrome_options.add_argument("user-agent=Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36")
            chrome_options.add_argument("--window-size=1920,1080")  # 避免默认小窗口触发响应式延迟
        chrome_options.add_argument('--user-data-dir={}'.format(user_data_path))
        if use_uc:
            web_driver = uc.Chrome(options=chrome_options)
        else:
            chrome_options.add_argument("--disable-blink-features=AutomationControlled")
            chrome_options.add_experimental_option("excludeSwitches", ["enable-automation"])
            service = Service(executable_path=os.path.join(script_path, 'driver', 'chromedriver.exe'))
            web_driver = webdriver.Chrome(service=service, options=chrome_options)
        web_driver.maximize_window()
        return web_driver
    except Exception as e:
        print(f'启动浏览器，遇到问题：{e}')
        return None

def close_browser(web_driver):
    if web_driver:
        try:
            web_driver.close()
            web_driver.quit()
        except Exception as e:
            print(f'关闭浏览器，遇到问题：{e}')

def get_localappdata():
    """
    获取Windows LocalAppData目录
    """
    # 方法1.1: 直接读取环境变量
    localappdata = os.environ.get('LOCALAPPDATA')

    if localappdata:
        return localappdata
    else:
        # 如果LOCALAPPDATA不存在，尝试构建路径
        userprofile = os.environ.get('USERPROFILE')
        if userprofile:
            return os.path.join(userprofile, 'AppData', 'Local')
        else:
            raise EnvironmentError("无法找到LocalAppData目录")
