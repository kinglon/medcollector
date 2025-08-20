import os
import shutil
import time
from datetime import datetime

import openpyxl


# 保存表格文件
def save_excel_file(save_path, excel_file_name, products):
    while True:
        try:
            # 从模版复制一份
            current_file_path = os.path.dirname(os.path.abspath(__file__))
            src_excel_file = os.path.join(current_file_path, 'configs', 'template.xlsx')
            dest_excel_file = str(os.path.join(save_path, excel_file_name))
            if os.path.exists(dest_excel_file):
                os.remove(dest_excel_file)
                time.sleep(0.2)
            shutil.copyfile(src_excel_file, dest_excel_file)

            workbook = openpyxl.load_workbook(dest_excel_file)
            sheet = workbook.worksheets[0]
            row = 2
            for i in range(len(products)):
                product = products[i]
                column = 1
                sheet.cell(row, column, str(i+1))
                column += 1
                sheet.cell(row, column, datetime.fromtimestamp(product['collect_time']).strftime('%Y-%m-%d %H:%M'))
                column += 1
                if product['platform'] == 1:
                    sheet.cell(row, column, '京东')
                elif product['platform'] == 2:
                    sheet.cell(row, column, '淘宝')
                column += 1
                if 'product_name' in product:
                    sheet.cell(row, column, product['product_name'])
                column += 1
                if 'product_specific' in product:
                    sheet.cell(row, column, product['product_specific'])
                column += 1
                if 'box_count' in product:
                    sheet.cell(row, column, product['box_count'])
                column += 1
                if 'product_sku' in product:
                    sheet.cell(row, column, product['product_sku'])
                column += 1
                if 'shop_name' in product:
                    sheet.cell(row, column, product['shop_name'])
                column += 1
                if 'product_price' in product:
                    sheet.cell(row, column, product['product_price'])
                column += 1
                if 'coupon_price' in product:
                    sheet.cell(row, column, product['coupon_price'])
                column += 3 # 跳过标准价/是否正价
                if 'product_link' in product:
                    sheet.cell(row, column, product['product_link'])
                row += 1
            workbook.save(dest_excel_file)
            break
        except Exception as e:
            print('保存数据遇到问题：{}'.format(e))
            print('如果表格文件被打开，请先关闭，过30秒程序将继续尝试保存')
            time.sleep(30)
