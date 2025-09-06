import json
import os

from myutil import get_localappdata


class Setting:
    __instance = None

    @staticmethod
    def get():
        if Setting.__instance is None:
            Setting.__instance = Setting()
        return Setting.__instance

    def __init__(self):
        # 报警时长秒数
        self.warning_duration = 30

        # 京东翻页间隔，秒
        self.jingdong_interval = 1

        # 淘宝翻页间隔，秒
        self.taobao_interval = 1

        # 药师帮翻页间隔，秒
        self.yaoshibang_interval = 1

        # 京东账号个数
        self.jingdong_account_count = 1

        # 淘宝账号个数
        self.taobao_account_count = 1

        # 药师帮账号个数
        self.yaoshibang_account_count = 1

        # 界面交互每次等待的秒数
        self.wait_seconds_per_time = 0.1

        # 界面交互等待次数_本地
        self.wait_count_local = 20

        # 界面交互等待次数_联网
        self.wait_count_network = 100

        # 开启测试
        self.enable_test = 0

        # 加载超时秒数
        self.load_timeout = 20

        # 采集器个数
        self.collector_count = 3

        # 保存方式，0保存到本地excel文件，1保存到数据库服务器
        self.save_mode = 1

        # 数据库服务器地址
        self.database_host = ''

        self.load()
        self.load2()

    def load(self):
        current_file_path = os.path.dirname(os.path.abspath(__file__))

        # 加载设置
        config_file_path = os.path.join(current_file_path, r'configs\configs.txt')
        with open(config_file_path, 'r', encoding='utf-8') as file:
            for line in file:
                # Remove newline characters and process each line
                processed_line = line.strip()
                if processed_line.find('#') == 0:
                    # 注释行忽略
                    continue
                parts = processed_line.split('=')
                if len(parts) != 2:
                    continue
                key = parts[0].strip()
                value = parts[1].strip()
                if key == '报警时长秒数':
                    self.warning_duration = int(value)
                elif key == '京东翻页间隔':
                    self.jingdong_interval = int(value) / 1000
                elif key == '淘宝翻页间隔':
                    self.taobao_interval = int(value) / 1000
                elif key == '药师帮翻页间隔':
                    self.yaoshibang_interval = int(value) / 1000
                elif key == '界面交互每次等待的毫秒数':
                    self.wait_seconds_per_time = int(value) / 1000
                elif key == '界面交互等待次数_本地':
                    self.wait_count_local = int(value)
                elif key == '界面交互等待次数_联网':
                    self.wait_count_network = int(value)
                elif key == '开启测试':
                    self.enable_test = int(value)
                elif key == '加载超时秒数':
                    self.load_timeout = int(value)
                elif key == '保存方式':
                    self.save_mode = int(value)
                elif key == '数据库服务器IP地址':
                    self.database_host = 'http://' + value

    # 从localappdata目录加载配置
    def load2(self):
        config_file_path = os.path.join(get_localappdata(), r'YaoPin\data\configs.json')
        if not os.path.exists(config_file_path):
            return

        with open(config_file_path, 'r', encoding='utf-8') as file:
            root = json.loads(file.read())
            self.collector_count = root['collector_count']
            self.jingdong_account_count = root['jingdong_count']
            self.taobao_account_count = root['taobao_count']
            self.yaoshibang_account_count = root['yaoshibang_count']