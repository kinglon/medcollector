import os
import shutil
import time
from datetime import datetime

import openpyxl

from platformutil import PlatformUtil


# 保存表格文件
def save_excel_file(save_path, excel_file_name, products):
    if len(products) == 0:
        print('没有数据，无需保存')
        return

    while True:
        try:
            platform_value = products[0]['platform']
            platform_eng_name = PlatformUtil.get().get_eng_name(platform_value)

            # 从模版复制一份
            current_file_path = os.path.dirname(os.path.abspath(__file__))
            src_excel_file = os.path.join(current_file_path, 'configs', f'template_{platform_eng_name}.xlsx')
            if not os.path.exists(src_excel_file):
                src_excel_file = os.path.join(current_file_path, 'configs', f'template.xlsx')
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
                sheet.cell(row, column, PlatformUtil.get().get_chn_name(product['platform']))

                # 药师帮，多一列，生产厂家
                if platform_value == 3:
                    column += 1
                    if 'manufactor' in product:
                        sheet.cell(row, column, product['manufactor'])

                column += 1
                if 'goods_title' in product:
                    sheet.cell(row, column, product['goods_title'])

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
                if 'shop_zhuti' in product:
                    sheet.cell(row, column, product['shop_zhuti'])

                column += 1
                if 'shop_province' in product:
                    sheet.cell(row, column, product['shop_province'])

                # 药师帮，多一列，有效期
                if platform_value == 3:
                    column += 1
                    if 'expired_date_utc' in product:
                        sheet.cell(row, column, datetime.fromtimestamp(product['expired_date_utc']).strftime('%Y-%m-%d'))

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
