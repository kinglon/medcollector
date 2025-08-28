import json
import logging
from django.http import JsonResponse, HttpResponseNotAllowed

from .errorcode import ErrorCode
from .models import Shop, Goods
from .utils import *

logger = logging.getLogger('shop')

def handle_shop_list(request):
    if request.method == 'POST':
        return create_shop(request)

    return HttpResponseNotAllowed(permitted_methods=['POST'])


def create_shop(request):
    try:
        request_body = json.loads(request.body)
        valid_keys = [field.name for field in Shop._meta.get_fields()]
        shop_data = {key: value for key, value in request_body.items() if key in valid_keys}
        Shop.objects.update_or_create(shop_name=shop_data['shop_name'],
                                      defaults=shop_data)

        # 更新所有商品的店铺信息
        goods_data = {
            'shop_zhuti': shop_data['shop_zhuti'],
            'shop_province': shop_data['shop_province']
        }
        Goods.objects.filter(shop_name=shop_data['shop_name']).update(**goods_data)

        response_body = make_response_body()
        return JsonResponse(response_body)
    except Exception as e:
        logger.error("creating shop have an error: {}".format(e))
        body = make_response_body(code=ErrorCode.WRONG_PARAM, msg=ErrorCode.WRONG_PARAM_MSG)
        return JsonResponse(body)