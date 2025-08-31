import json
import requests

from setting import Setting


class BackendHttpClient:
    def __init__(self):
        self.host = Setting.get().database_host
        self.proxies = {"http": "", "https": ""}
        self.timeout = 30
        self.cookies = ''

    def get_common_request_header(self):
        headers = {
            'Content-Type': 'application/json',
            'Accept': 'application/json, text/plain, */*',
            'Accept-Encoding': 'gzip, deflate, br, zstd',
            'Accept-Language': 'zh-CN,zh;q=0.9,en;q=0.8',
            'Origin': self.host,
            'Referer': self.host,
            'User-Agent': 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/121.0.0.0 Safari/537.36',
            'Cookie': self.cookies
        }
        return headers

    # 创建商品
    # 返回 (request success, error_message)
    def create_goods(self, products):
        error_result = (False, '')

        try:
            url = self.host + '/app/v1/goodses/'
            headers = self.get_common_request_header()
            body = json.dumps(products)
            response = requests.post(url, headers=headers, data=body, proxies=self.proxies, timeout=self.timeout)
            if not response.ok:
                print("创建商品失败，错误是：{}".format(response))
                return error_result
            else:
                data = response.content.decode('utf-8')
                root = json.loads(data)
                if root['code'] != 200:
                    print("创建商品失败，错误是：{}".format(root['message']))
                    return error_result
                return True, ''
        except Exception as e:
            print("创建商品失败，错误是：{}".format(e))
            return error_result