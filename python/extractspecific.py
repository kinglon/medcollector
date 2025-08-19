import re
import pandas as pd


# 从产品名称提取产品规格
class ExtractSpecific:
    def __init__(self):
        # 提取正则表达式
        self.patterns = []
        self.init_patters()

    def init_patters(self):
        # 匹配单位：g、mg、ml、l
        # 匹配包装单位：片|支|粒|瓶|袋
        pattern = r"""
                \d+\.?\d*      # 数字（如50或0.1）
                (?:g|mg|ug|ml|l)    # 单位
                \*             # 分隔符*
                \d+            # 数量
                (?:片|支|粒|瓶|板)       # 包装单位
            """
        self.patterns.append(pattern)

    def get_specific(self, product_name):
        for pattern in self.patterns:
            matches = re.findall(pattern, product_name, re.VERBOSE)
            if len(matches) > 0 and len(matches[0]) > 0:
                return matches[0]
        return ''

def test():
    file_path = r"C:\yejinlong\cpp\medcollector\python\data\京东\胃复春胶囊60粒_20250818.xlsx"
    df = pd.read_excel(file_path, engine='openpyxl')

    extracter = ExtractSpecific()
    for index, row in df.iterrows():
        e_value = row['产品名称']

        # 提取规格并存入I列
        df.at[index, '产品规格'] = extracter.get_specific(e_value)

    with pd.ExcelWriter(file_path, engine='openpyxl', mode='a', if_sheet_exists='overlay') as writer:
        df.to_excel(writer, index=False, sheet_name='Sheet1')

if __name__ == '__main__':
    test()


