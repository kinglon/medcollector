from django.urls import path

from . import goodsviews
from . import shopviews

urlpatterns = [
    # 商品管理
    path('v1/goodses/', goodsviews.handle_goods_list), # POST创建商品，GET获取商品列表
    path('v1/goodses/<str:goods_id>/', goodsviews.handle_goods), # PUT修改商品列表

    # 店铺管理
    path('v1/shops/', shopviews.handle_shop_list), # POST创建店铺
]
