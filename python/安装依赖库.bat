@echo off
cd /d %~dp0
start cmd /k "pip install -i https://pypi.tuna.tsinghua.edu.cn/simple pandas openpyxl selenium numpy==1.26.0 comtypes requests beautifulsoup4 undetected-chromedriver pywin32"
