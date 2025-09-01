import json
import logging
import os.path

from django.http import JsonResponse, HttpResponseServerError, FileResponse
from .errorcode import ErrorCode
from .pathutil import PathUtil
from .utils import *

logger = logging.getLogger('file')

def download_file(request):
    try:
        request_body = json.loads(request.body)
        file_name = request_body['file_name']
        file_path = os.path.join(PathUtil.get_file_root_path(), file_name)
        if not os.path.exists(file_path):
            logger.error(f"the file ({file_name}) not found")
            return JsonResponse(make_response_body(code=ErrorCode.DATA_NOT_EXIST,
                                                   msg=ErrorCode.DATA_NOT_EXIST_MSG))

        return FileResponse(open(file_path, 'rb'))
    except Exception as e:
        logger.error("downloading file has error: {}".format(e))
        return HttpResponseServerError("Internal Server Error. Please try again later.")