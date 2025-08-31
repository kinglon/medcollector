import json
import logging
from decimal import Decimal

from django.core.paginator import Paginator
from django.db.models import F
from django.forms import model_to_dict
from django.http import JsonResponse, HttpResponseNotAllowed

from .errorcode import ErrorCode
from .models import Goods, Shop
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
                goods_data['shop_zhuti'] = shop.shop_zuti
                if 'shop_province' not in goods_data or len(goods_data['shop_province']) == 0:
                    goods_data['shop_province'] = shop.shop_province

            Goods.objects.update_or_create(product_id=goods_data['product_id'],
                                           platform=goods_data['platform'],
                                           product_sku=goods_data['product_sku'],
                                           defaults=goods_data)
        response_body = make_response_body()
        return JsonResponse(response_body)
    except Exception as e:
        logger.error("creating goods have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)

def list_goods(request):
    try:
        # 获取分页信息
        page = int(request.GET.get('page'))
        page_size = int(request.GET.get('page_size'))
        if page is None or page_size is None or page_size > 100 or page <= 0:
            logger.error('invalid page param')
            return JsonResponse(make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG))

        # 获取筛查条件
        search_keys = ['product_id', 'platform', 'product_specific']
        search_conditions = {}
        for search_key in search_keys:
            if search_key in request.GET:
                search_conditions[search_key] = request.GET[search_key]

        # 判断是否有价差条件，1正价 2负价
        if 'jiacha' in request.GET:
            if request.GET.get('jiacha') == '1':
                search_conditions['product_price__gte'] = F('std_price')
            elif request.GET.get('jiacha') == '2':
                search_conditions['product_price__lt'] = F('std_price')

        # 根据条件筛查
        goodses = Goods.objects.filter(**search_conditions).order_by('-collect_time')
        total_count = goodses.count()
        page_goodses = Paginator(goodses, page_size).page(page)

        # 构造响应数据
        data_list = []
        for goods in page_goodses:
            goods_obj = model_to_dict(goods)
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
        Goods.objects.filter(id=int(goods_id)).update(**goods_data)
        response_body = make_response_body()
        return JsonResponse(response_body)
    except Exception as e:
        logger.error("updating goods have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)