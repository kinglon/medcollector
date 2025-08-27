from django.http import JsonResponse

from app.errorcode import ErrorCode
from app.utils import make_response_body


class Middleware:
    def __init__(self, get_response):
        self.get_response = get_response

    def __call__(self, request):
        # 目前不支持登录，不需要认证
        response = self.get_response(request)
        return response

        # if request.path.find('/auth/login') >= 0:
        #     response = self.get_response(request)
        #     return response
        #
        # if not request.user.is_authenticated:
        #     return JsonResponse(
        #         make_response_body(code=ErrorCode.NOT_LOGIN, msg=ErrorCode.NOT_LOGIN_MSG))
        #
        # response = self.get_response(request)
        # return response
