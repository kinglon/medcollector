class ErrorCode:
    # 用户名密码错误
    WRONG_USERNAME_PASSWORD = 300
    WRONG_USERNAME_PASSWORD_MSG = '用户名密码错误'

    # 参数错误
    WRONG_PARAM = 301
    WRONG_PARAM_MSG = '参数错误'

    # 数据已存在
    DATA_EXIST = 302
    DATA_EXIST_MSG = '数据已存在'

    # 无权限
    NO_PERMISSION = 303
    NO_PERMISSION_MSG = '无权限'

    # 数据不存在
    DATA_NOT_EXIST = 304
    DATA_NOT_EXIST_MSG = '数据不存在'

    # 用户正在使用中
    IN_USING = 305
    IN_USING_MSG = '用户正在使用中'

    # 用户名为空
    USER_NAME_EMPTY = 306
    USER_NAME_EMPTY_MSG = '用户名为空'

    # 用户名已存在
    USER_NAME_EXIST = 307
    USER_NAME_EXIST_MSG = '用户名已存在'

    # 角色不可用
    ROLE_DISABLE = 308
    ROLE_DISABLE_MSG = '角色不可用'

    # 密码为空
    PASSWORD_EMPTY = 309
    PASSWORD_EMPTY_MSG = '密码为空'

    # 账号禁用中
    ACCOUNT_DISABLE = 313
    ACCOUNT_DISABLE_MSG = '账号禁用中'

    # 密码错误
    PASSWORD_WRONG = 314
    PASSWORD_WRONG_MSG = '密码错误'

    # 未登录
    NOT_LOGIN = 401
    NOT_LOGIN_MSG = '未登录'
