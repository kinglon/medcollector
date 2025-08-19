# 采集基类
class CollectorBase:
    def __init__(self):
        # 浏览器
        self.web_driver = None

        # 搜索产品名称
        self.product_name = ''

        # 采集产品信息列表
        self.products = []

        # 标志是否需要登录
        self.need_login = False

    def run(self):
        pass