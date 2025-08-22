import os


class JsCodeUtil:
    # 获取京东商品信息
    get_jingdong_goods_info = ''

    # 获取淘宝商品信息
    get_taobao_goods_info = ''

    # 获取药师帮商品信息
    get_yaoshibang_goods_info = ''

    @staticmethod
    def load_js_code():
        current_path = os.path.split(os.path.abspath(__file__))[0]
        js_path = os.path.join(current_path, 'js')
        with open(os.path.join(js_path, 'JingDong', 'getGoodsInfo.txt'), 'r', encoding='utf-8') as file:
            JsCodeUtil.get_jingdong_goods_info = file.read()

        with open(os.path.join(js_path, 'TaoBao', 'getGoodsInfo.txt'), 'r', encoding='utf-8') as file:
            JsCodeUtil.get_taobao_goods_info = file.read()

        with open(os.path.join(js_path, 'YaoShiBang', 'getGoodsInfo.txt'), 'r', encoding='utf-8') as file:
            JsCodeUtil.get_yaoshibang_goods_info = file.read()