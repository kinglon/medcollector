import os


class PathUtil:
    # 获取保存文件的根目录
    @staticmethod
    def get_file_root_path():
        script_dir = os.path.dirname(os.path.abspath(__file__))
        file_path = os.path.join(script_dir, '..', 'data', 'file')
        if not os.path.exists(file_path):
            os.makedirs(file_path, exist_ok=True)
        return file_path

    # 获取configs目录
    @staticmethod
    def get_config_root_path():
        script_dir = os.path.dirname(os.path.abspath(__file__))
        file_path = os.path.join(script_dir, '..', 'configs')
        return file_path