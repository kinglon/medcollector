from django.urls import path

from . import goodsviews
from . import shopviews
from . import fileviews

urlpatterns = [
    # 商品管理
    path('v1/goodses/', goodsviews.handle_goods_list), # POST创建商品，GET获取商品列表
    path('v1/goodses/export/', goodsviews.create_export_task), # POST创建导出任务
    path('v1/goodses/export/<str:task_id>/', goodsviews.handle_export_task), # GET获取导出任务进度，DELETE删除导出任务
    path('v1/goodses/summary/product_specific/', goodsviews.summary_product_specific), # POST统计规格列表
    path('v1/goodses/set_std_price/', goodsviews.set_std_price), # POST设置标准价格
    path('v1/goodses/<str:goods_id>/', goodsviews.handle_goods), # PUT修改商品列表

    # 店铺管理
    path('v1/shops/', shopviews.handle_shop_list), # POST创建店铺

    # 文件下载
    path('v1/files/download/', fileviews.download_file), # POST 下载文件
]
