# 采集基类
class CollectorBase:
    def __init__(self):
        # 搜索产品名称
        self.product_name = ''

        # 采集产品信息列表
        self.products = []

    def run(self):
        pass