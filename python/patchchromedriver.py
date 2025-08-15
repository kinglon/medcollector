import os
import shutil
import myutil

def main():
    # 使用undetect chromedriver启动浏览器获取undetect chromedriver
    patched_path = r'C:\Users\yejinlong\AppData\Roaming\undetected_chromedriver\undetected_chromedriver.exe'
    if os.path.exists(patched_path):
        os.remove(patched_path)
    web_driver = myutil.start_browser('default', False, True)
    myutil.close_browser(web_driver)

    # 替换到目标路径
    script_path = os.path.split(os.path.abspath(__file__))[0]
    target_path = os.path.join(script_path, 'driver', 'chromedriver.exe')
    if os.path.exists(target_path):
        os.remove(target_path)
    shutil.copyfile(patched_path, target_path)


if __name__ == "__main__":
    main()