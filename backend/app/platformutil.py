# 平台指
import threading

JINGDONG_PLATFORM_VALUE = 1
TAOBAO_PLATFORM_VALUE = 2
YAOSHIBANG_PLATFORM_VALUE = 3

# 平台数值、英文名、中文名之间的转换
class PlatformItem:
    def __init__(self, value, eng_name, chn_name):
        # 平台数值
        self.value = value

        # 英文名字
        self.eng_name = eng_name

        # 中文名字
        self.chn_name = chn_name

class PlatformUtil:
    __instance = None

    __lock = threading.Lock()

    @staticmethod
    def get():
        if PlatformUtil.__instance:
            return PlatformUtil.__instance

        with PlatformUtil.__lock:
            if PlatformUtil.__instance is None:
                PlatformUtil.__instance = PlatformUtil()
            return PlatformUtil.__instance

    def __init__(self):
        # 支持的平台列表
        self.platforms = []
        self.platforms.append(PlatformItem(JINGDONG_PLATFORM_VALUE, 'jingdong', '京东'))
        self.platforms.append(PlatformItem(TAOBAO_PLATFORM_VALUE, 'taobao', '淘宝'))
        self.platforms.append(PlatformItem(YAOSHIBANG_PLATFORM_VALUE, 'yaoshibang', '药师帮'))

    # 根据名字获取平台数值，返回0表示没找到
    def get_value(self, name):
        for platform in self.platforms:
            if platform.eng_name == name or platform.chn_name == name:
                return platform.value
        return 0

    # 根据平台数值获取英文名称，返回空串表示没找到
    def get_eng_name(self, value):
        for platform in self.platforms:
            if platform.value == value:
                return platform.eng_name
        return ''

    # 根据平台数值获取中文名称，返回空串表示没找到
    def get_chn_name(self, value):
        for platform in self.platforms:
            if platform.value == value:
                return platform.chn_name
        return ''