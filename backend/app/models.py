from django.db import models


class Goods(models.Model):
    # 产品ID
    product_id = models.IntegerField(
        null=False
    )

    # 平台，1 京东 2 淘宝 3 药师帮
    platform = models.IntegerField(
        null=False
    )

    # 采集时间戳，utc，单位秒
    collect_time = models.IntegerField(
        null=False
    )

    # 生产厂家
    manufactor = models.CharField(
        max_length=100,
        default=""
    )

    # 商品标题
    goods_title = models.CharField(
        max_length=200,
        null=False
    )

    # 产品名称
    product_name = models.CharField(
        max_length=100,
        null=False
    )

    # 规格
    product_specific = models.CharField(
        max_length=100,
        default=""
    )

    # 盒数
    box_count = models.CharField(
        max_length=10,
        default=""
    )

    # 产品编号
    product_sku = models.CharField(
        max_length=50,
        null=False
    )

    # 店铺名称
    shop_name = models.CharField(
        max_length=100,
        null=False
    )

    # 主体
    shop_zhuti = models.CharField(
        max_length=100,
        default=""
    )

    # 省份
    shop_province = models.CharField(
        max_length=50,
        default=""
    )

    # 有效期
    expired_date = models.CharField(
        max_length=50,
        default=""
    )

    # 产品价格
    product_price = models.DecimalField(
        max_digits=10,
        decimal_places=2,
        null=False
    )

    # 券后价格
    coupon_price = models.CharField(
        max_length=50,
        default=""
    )

    # 标准价格
    std_price = models.DecimalField(
        max_digits=10,
        decimal_places=2,
        default=0.00
    )

    # 产品链接
    product_link = models.CharField(
        max_length=500,
        null=False
    )

    # 低价次数
    dijia_count = models.IntegerField(
        default=0
    )

    # 是否通知，1 通知 0 未通知
    notify = models.IntegerField(
        default=0
    )

    # 是否整改，1 整改 0 未整改
    zhenggai = models.IntegerField(
        default=0
    )

    # 整改时间，UTC，单位秒
    zhenggai_at = models.IntegerField(
        default=0
    )

    # 标记是否无效，1 无效 0 有效
    invalid = models.IntegerField(
        default=0
    )

    class Meta:
        db_table = 'goods'  # 数据库表名
        indexes = [
            models.Index(fields=['product_id', 'platform']),
            models.Index(fields=['shop_name'])
        ]

class Shop(models.Model):
    # 店铺名称
    shop_name = models.CharField(
        max_length=100,
        null=False
    )

    # 店铺主体
    shop_zhuti = models.CharField(
        max_length=100,
        null=False
    )

    # 店铺省份
    shop_province = models.CharField(
        max_length=50,
        default=''
    )

    class Meta:
        db_table = 'shop'  # 数据库表名
        indexes = [
            models.Index(fields=['shop_name'])
        ]