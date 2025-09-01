import threading
import uuid


class GoodsExportTask:
    def __init__(self):
        # 任务id
        self.task_id = ''

        # 进度百分比
        self.progress = 0

        # 标记是否完成
        self.finish = False

        # 标记是否成功
        self.success = False

        # 如果失败，错误原因
        self.error = ''

        # 导出的文件名
        self.file_name = ''

# 导出商品任务管理器
class GoodsExportTaskManager:
    __instance = None

    __lock = threading.Lock()

    @staticmethod
    def get():
        if GoodsExportTaskManager.__instance:
            return GoodsExportTaskManager.__instance

        with GoodsExportTaskManager.__lock:
            if GoodsExportTaskManager.__instance is None:
                GoodsExportTaskManager.__instance = GoodsExportTaskManager()
            return GoodsExportTaskManager.__instance

    def __init__(self):
        # 任务列表
        self.task_list: list[GoodsExportTask] = []

    # 创建任务，返回任务id
    def create_task(self):
        with GoodsExportTaskManager.__lock:
            task = GoodsExportTask()
            task.task_id = str(uuid.uuid4())
            self.task_list.append(task)
            return task.task_id

    def delete_task(self, task_id: str):
        with GoodsExportTaskManager.__lock:
            for i in range(len(self.task_list)):
                if self.task_list[i].task_id == task_id:
                    del self.task_list[i]
                    break

    # 返回任务的json对象
    def get_task(self, task_id: str):
        with GoodsExportTaskManager.__lock:
            for i in range(len(self.task_list)):
                if self.task_list[i].task_id == task_id:
                    task_json = {
                        'task_id': self.task_list[i].task_id,
                        'progress': self.task_list[i].progress,
                        'finish': self.task_list[i].finish,
                        'success': self.task_list[i].success,
                        'error': self.task_list[i].error,
                        'file_name': self.task_list[i].file_name
                    }
                    return task_json
        return None

    def set_progress(self, task_id: str, progress: int):
        with GoodsExportTaskManager.__lock:
            for task in self.task_list:
                if task.task_id == task_id:
                    task.progress = progress
                    break

    def set_finish(self, task_id: str, success: bool, filename: str, error: str):
        with GoodsExportTaskManager.__lock:
            for task in self.task_list:
                if task.task_id == task_id:
                    task.finish = True
                    task.success = success
                    task.error = error
                    task.file_name = filename
                    break