import json
import logging
import os
import shutil
import threading
import uuid
from datetime import datetime
from decimal import Decimal

import openpyxl
from django.core.paginator import Paginator
from django.db.models import F
from django.forms import model_to_dict
from django.http import JsonResponse, HttpResponseNotAllowed

from .errorcode import ErrorCode
from .goodsexporttaskmanager import GoodsExportTaskManager
from .models import Goods, Shop
from .pathutil import PathUtil
from .platformutil import PlatformUtil
from .utils import *

logger = logging.getLogger('goods')

def handle_goods_list(request):
    if request.method == 'POST':
        return create_goods(request)

    if request.method == 'GET':
        return list_goods(request)

    return HttpResponseNotAllowed(permitted_methods=['POST', 'GET'])


def create_goods(request):
    try:
        std_price_list = {}
        request_bodies = json.loads(request.body)
        for request_body in request_bodies:
            valid_keys = [field.name for field in Goods._meta.get_fields()]
            goods_data = {key: value for key, value in request_body.items() if key in valid_keys}

            if 'product_price' in goods_data:
                goods_data['product_price'] = Decimal(goods_data['product_price'])
            if 'coupon_price' in goods_data:
                goods_data['coupon_price'] = Decimal(goods_data['coupon_price'])

            # 获取店铺信息
            shop = Shop.objects.filter(shop_name=goods_data['shop_name']).first()
            if shop:
                goods_data['shop_zhuti'] = shop.shop_zhuti
                if 'shop_province' not in goods_data or len(goods_data['shop_province']) == 0:
                    goods_data['shop_province'] = shop.shop_province

            goods, _ = Goods.objects.update_or_create(product_id=goods_data['product_id'],
                                           platform=goods_data['platform'],
                                           product_sku=goods_data['product_sku'],
                                           defaults=goods_data)

            # 更新低价次数
            if goods.product_price < goods.std_price:
                if goods.dijia_count == 0 or goods.notify:
                    goods.dijia_count += 1
                    goods.notify = 0

            # 更新标准价格
            if goods.product_specific not in std_price_list:
                # 从数据库查找第一个相同规格的标准价格
                same_specific_goods = Goods.objects.filter(product_id=goods.product_id,
                                     platform=goods.platform,
                                     product_specific=goods.product_specific).first()
                if same_specific_goods:
                    std_price_list[goods.product_specific] = same_specific_goods.std_price
            if goods.product_specific in std_price_list:
                goods.std_price = std_price_list[goods.product_specific]

            # 保存到数据库
            goods.save()
        response_body = make_response_body()
        return JsonResponse(response_body)
    except Exception as e:
        logger.error("creating goods have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)

def get_list_goods_search_condition(params):
    # 获取筛查条件
    search_keys = ['product_id', 'platform', 'product_specific']
    search_conditions = {}
    for search_key in search_keys:
        if search_key in params:
            search_conditions[search_key] = params[search_key]
            if search_key == 'platform':
                search_conditions[search_key] = int(search_conditions[search_key])

    # 判断是否有价差条件，1正价 2负价
    if 'jiacha' in params:
        jiacha = int(params.get('jiacha'))
        if jiacha == 1:
            search_conditions['product_price__gte'] = F('std_price')
        elif jiacha == 2:
            search_conditions['product_price__lt'] = F('std_price')

    # 只返回有效
    search_conditions['invalid'] = 0

    return search_conditions

def list_goods(request):
    try:
        # 获取分页信息
        page = int(request.GET.get('page'))
        page_size = int(request.GET.get('page_size'))
        if page is None or page_size is None or page_size > 100 or page <= 0:
            logger.error('invalid page param')
            return JsonResponse(make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG))

        # 根据条件筛查
        search_conditions = get_list_goods_search_condition(request.GET)
        goodses = Goods.objects.filter(**search_conditions).order_by('-collect_time')
        total_count = goodses.count()
        page_goodses = Paginator(goodses, page_size).page(page)

        # 构造响应数据
        data_list = []
        for goods in page_goodses:
            goods_obj = model_to_dict(goods)
            goods_obj["product_price"] = str(goods_obj["product_price"])
            goods_obj["coupon_price"] = str(goods_obj["coupon_price"])
            goods_obj["std_price"] = str(goods_obj["std_price"])
            data_list.append(goods_obj)
        response_body = make_response_body(data=make_response_data_list(total_count, data_list))
        return JsonResponse(response_body)
    except Exception as e:
        logger.error("listing goods have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)

def handle_goods(request, goods_id):
    if request.method == 'PUT':
        return update_goods(request, goods_id)

    return HttpResponseNotAllowed(permitted_methods=['PUT'])

def update_goods(request, goods_id):
    try:
        request_body = json.loads(request.body)
        valid_keys = [field.name for field in Goods._meta.get_fields()]
        goods_data = {key: value for key, value in request_body.items() if key in valid_keys}
        if 'product_price' in goods_data:
            goods_data['product_price'] = Decimal(goods_data['product_price'])
        if 'coupon_price' in goods_data:
            goods_data['coupon_price'] = Decimal(goods_data['coupon_price'])
        if 'std_price' in goods_data:
            goods_data['std_price'] = Decimal(goods_data['std_price'])

        Goods.objects.filter(id=int(goods_id)).update(**goods_data)
        response_body = make_response_body()
        return JsonResponse(response_body)
    except Exception as e:
        logger.error("updating goods have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)

def export_task_thread(search_conditions, task_id):
    try:
        # 获取平台英文名
        platform_value = search_conditions['platform']
        platform_eng_name = PlatformUtil.get().get_eng_name(platform_value)

        # 从模版复制一份
        src_excel_file = os.path.join(PathUtil.get_config_root_path(), f'template_{platform_eng_name}.xlsx')
        if not os.path.exists(src_excel_file):
            src_excel_file = os.path.join(PathUtil.get_config_root_path(), f'template.xlsx')
        dest_excel_file_name = str(uuid.uuid4())+'.xlsx'
        dest_excel_file = os.path.join(PathUtil.get_file_root_path(), dest_excel_file_name)
        shutil.copyfile(src_excel_file, dest_excel_file)

        # 逐个写入到表格
        goodses = Goods.objects.filter(**search_conditions).order_by('-collect_time')
        total = goodses.count()
        workbook = openpyxl.load_workbook(dest_excel_file)
        sheet = workbook.worksheets[0]
        row = 2
        current = 1
        for goods in goodses:
            product = model_to_dict(goods)

            column = 1
            sheet.cell(row, column, str(current))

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
                if 'expired_date' in product:
                    sheet.cell(row, column, product['expired_date'])

            column += 1
            if 'product_price' in product:
                sheet.cell(row, column, str(product['product_price']))

            column += 1
            if 'coupon_price' in product:
                sheet.cell(row, column, str(product['coupon_price']))

            column += 1
            if product['std_price'] != Decimal("0"):
                sheet.cell(row, column, str(product['std_price']))

            column += 1
            if product['std_price'] != Decimal("0") and product['product_price'] != Decimal("0"):
                if product['product_price'] >= product['std_price']:
                    sheet.cell(row, column, '是')
                else:
                    sheet.cell(row, column, '否')

            column += 1
            if 'product_link' in product:
                sheet.cell(row, column, product['product_link'])

            column += 1
            sheet.cell(row, column, str(product['dijia_count']))

            column += 1
            sheet.cell(row, column, '是' if product['notify']==1 else '否')

            column += 1
            sheet.cell(row, column, '是' if product['zhenggai'] == 1 else '否')

            column += 1
            if product['zhenggai_at'] > 0:
                sheet.cell(row, column, datetime.fromtimestamp(product['zhenggai_at']).strftime('%Y-%m-%d %H:%M'))

            if current % 100 == 0:
                GoodsExportTaskManager.get().set_progress(task_id, current*100//total)

            row += 1
            current += 1

        workbook.save(dest_excel_file)

        GoodsExportTaskManager.get().set_finish(task_id, True, dest_excel_file_name, '')

    except Exception as e:
        logger.error("export goods have an error: {}".format(e))
        GoodsExportTaskManager.get().set_finish(task_id, False, '', str(e))

def create_export_task(request):
    try:
        request_body = json.loads(request.body)
        search_conditions = get_list_goods_search_condition(request_body)
        task_id = GoodsExportTaskManager.get().create_task()

        t = threading.Thread(target=export_task_thread, args=(search_conditions, task_id))
        t.start()

        data = {
            'task_id': task_id
        }
        response_body = make_response_body(data=data)
        return JsonResponse(response_body)
    except Exception as e:
        logger.error("creating export task have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)

def handle_export_task(request, task_id):
    if request.method == 'GET':
        return get_export_task(request, task_id)

    if request.method == 'DELETE':
        return delete_export_task(request, task_id)

    return HttpResponseNotAllowed(permitted_methods=['GET', 'DELETE'])

def get_export_task(_, task_id):
    try:
        data = GoodsExportTaskManager.get().get_task(task_id)
        if data is None:
            body = make_response_body(code=ErrorCode.DATA_NOT_EXIST, msg=ErrorCode.DATA_NOT_EXIST_MSG)
            return JsonResponse(body)
        else:
            body = make_response_body(data=data)
            return JsonResponse(body)
    except Exception as e:
        logger.error("getting export task have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)

def delete_export_task(_, task_id):
    try:
        # 删除表格文件
        task = GoodsExportTaskManager.get().get_task(task_id)
        if task:
            excel_file_path = os.path.join(PathUtil.get_file_root_path(), task['file_name'])
            if os.path.exists(excel_file_path):
                os.remove(excel_file_path)

        # 删除任务对象
        GoodsExportTaskManager.get().delete_task(task_id)
        return JsonResponse(make_response_body())
    except Exception as e:
        logger.error("deleting export task have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)

def summary_product_specific(request):
    try:
        request_body = json.loads(request.body)
        queryset = Goods.objects.filter(product_id=request_body['product_id'], platform=request_body['platform'])
        product_specifics = list(queryset.values_list('product_specific', flat=True).distinct())
        return JsonResponse(make_response_body(data=make_response_data_list(len(product_specifics), product_specifics)))
    except Exception as e:
        logger.error("summarizing product specific have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)

def set_std_price(request):
    try:
        request_body = json.loads(request.body)
        queryset = Goods.objects.filter(product_id=request_body['product_id'],
                                        platform=request_body['platform'],
                                        product_specific=request_body['product_specific'])
        queryset.update(std_price=request_body['std_price'])
        return JsonResponse(make_response_body())
    except Exception as e:
        logger.error("setting std price have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)