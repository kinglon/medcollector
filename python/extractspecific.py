import re
import pandas as pd


# 从产品名称提取产品规格
class ExtractSpecific:
    def __init__(self):
        # 提取正则表达式
        self.patterns = []
        self.init_patters()

    def init_patters(self):
        # 单位
        unit = 'g|mg|ug|ml|l|粒|片|支|瓶|板|袋|丸'

        # 分隔符
        seperator = ':*'

        # 4个字段
        pattern = r"""
                    \d+\.?\d*      # 数字
                    (?:UNIT)       # 单位
                    [SEPERATOR]    # 分隔符
                    \d+\.?\d*      # 数字
                    (?:UNIT)       # 单位
                    [SEPERATOR]    # 分隔符
                    \d+            # 数字
                    (?:UNIT)       # 单位
                    [SEPERATOR]    # 分隔符
                    \d+            # 数字
                    (?:UNIT)       # 单位
                """
        self.patterns.append(pattern.replace('UNIT', unit).replace('SEPERATOR', seperator))

        # 3个字段
        pattern = r"""
                    \d+\.?\d*      # 数字
                    (?:UNIT)       # 单位
                    [SEPERATOR]    # 分隔符
                    \d+\.?\d*      # 数字
                    (?:UNIT)       # 单位
                    [SEPERATOR]    # 分隔符
                    \d+            # 数字
                    (?:UNIT)       # 单位
                """
        self.patterns.append(pattern.replace('UNIT', unit).replace('SEPERATOR', seperator))

        # 2个字段
        pattern = r"""
                    \d+\.?\d*      # 数字
                    (?:UNIT)       # 单位
                    [SEPERATOR]    # 分隔符
                    \d+\.?\d*      # 数字
                    (?:UNIT)       # 单位
                """
        self.patterns.append(pattern.replace('UNIT', unit).replace('SEPERATOR', seperator))

        # 1个字段
        pattern = r"""
                    \d+\.?\d*      # 数字
                    (?:UNIT)       # 单位
                """
        self.patterns.append(pattern.replace('UNIT', unit).replace('SEPERATOR', seperator))

    # 从商品标题提取商品规格
    def get_specific(self, goods_title):
        # 商品标题先进行规范
        goods_title = goods_title.replace(' ', '').replace('：', ':').lower()
        for pattern in self.patterns:
            matches = re.findall(pattern, goods_title, re.VERBOSE)
            if matches and len(matches) > 0:
                return matches[-1]
        return ''

    # 从商品标题提取盒数
    @staticmethod
    def get_box_count(goods_title):
        # 明确说明，几盒装
        goods_title = goods_title.replace(' ', '').replace('盒包邮', '')
        match = re.search(r'(\d+)盒装', goods_title)
        if match:
            box_count = match.group(1)  # 提取数字部分
            return box_count

        # 含在规格里面，0.15g:12.5mg*28片/盒，按1盒算
        if '/盒' in goods_title:
            return '1'

        return ''

def test():
    extracter = ExtractSpecific()
    goods_titles = [
        '35盒包邮 倍悦 厄贝沙坦氢氯噻嗪片150mg*12.5mg*7片*4板',
        '诺得尚缬沙坦氢氯噻嗪片 80mg:12.5mg*14片',
        '倍悦厄贝沙坦氢氯噻嗪片 0.15g:12.5mg*28片',
        '倍悦厄贝沙坦氢氯噻嗪片 150mg:12.5mg*28片',
        '倍怡 50mg：12.5mg*28片',
        '10盒包邮 金花 金天格胶囊0.4g*12粒*2板',
        '20盒包邮 倍怡 氯沙坦钾片100mg*7片*2板',
        '10盒包邮 金花 金天格胶囊0.4g*12粒',
        '40瓶包邮 上龙 六味地黄丸(浓缩丸)200丸'
    ]
    for good_title in goods_titles:
        print(extracter.get_specific(good_title))

    file_path = r"C:\yejinlong\cpp\medcollector\python\data\京东\胃复春胶囊60粒_20250818.xlsx"
    df = pd.read_excel(file_path, engine='openpyxl')

    for index, row in df.iterrows():
        e_value = row['产品名称']

        # 提取规格并存入I列
        df.at[index, '产品规格'] = extracter.get_specific(e_value)

    with pd.ExcelWriter(file_path, engine='openpyxl', mode='a', if_sheet_exists='overlay') as writer:
        df.to_excel(writer, index=False, sheet_name='Sheet1')

if __name__ == '__main__':
    test()


