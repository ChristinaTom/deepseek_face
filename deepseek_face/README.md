# DeepSeek Face

基于百度 AI 开放平台的人脸识别与 OCR 记录系统，同时集成 DeepSeek 大语言模型进行文件内容分析。

## 项目简介

本项目包含两个核心程序：

### 1. main — 实时人脸识别 + OCR 记录

通过摄像头实时采集画面，使用 OpenCV Haar 级联分类器检测人脸，将人脸图片通过百度 AI 人脸搜索 API（V3）进行身份识别。同时对检测到的人脸区域执行百度 OCR 文字识别，并将识别时间、用户 ID、置信度、OCR 文字结果记录到 `record.csv` 文件中。

- 在摄像头画面中实时显示用户 ID、时间戳和 OCR 识别文字
- 仅采信置信度大于 80 分的识别结果
- 数据自动追加写入 `record.csv`

### 2. deepseek_AS — DeepSeek AI 文件分析助手

读取本地文本文件内容，结合用户提出的问题，调用 DeepSeek Chat API（deepseek-chat 模型）进行分析回答。结果输出到屏幕，同时保存至 `report.txt`，并将问答记录追加到 `record.csv` 中。

- 用法：`./deepseek_AS <文件路径> <问题>`
- 输出：终端显示 + `report.txt` + `record.csv`

## 目录结构

```
├── base/
│   ├── base.h          # 百度 AI 授权与基础请求类
│   ├── base64.h        # Base64 编解码
│   ├── http.h          # HTTP 请求封装
│   └── utils.h         # 工具函数
├── face.h              # 百度人脸识别 API 封装
├── ocr.h               # 百度 OCR 文字识别 API 封装
├── main.cpp            # 实时人脸识别 + OCR 主程序
├── deepseek_AS.cpp     # DeepSeek AI 对话主程序
├── record.csv          # 识别/问答记录文件
└── README.md
```

> 其余头文件（`image_censor.h`、`nlp.h`、`speech.h` 等）为百度 AI SDK 提供的其他服务模块，本项目核心代码暂未直接使用。

## 环境要求

推荐使用 **Ubuntu 22.04.5 LTS**。

### 安装依赖

```bash
# 更新软件包列表
sudo apt update

# 安装 OpenCV 开发库
sudo apt install -y libopencv-dev

# 安装 libcurl (SSL 支持)
sudo apt install -y libcurl4-openssl-dev

# 安装 libcrypto (OpenSSL)
sudo apt install -y libssl-dev

# 安装 jsoncpp
sudo apt install -y libjsoncpp-dev

# 安装 g++ 编译器及标准库
sudo apt install -y build-essential

# 安装 pkg-config（用于编译时获取 OpenCV 参数）
sudo apt install -y pkg-config
```

### 查看已安装库的版本

```bash
# OpenCV 版本
pkg-config --modversion opencv4

# libcurl 版本
curl --version | head -1

# OpenSSL 版本
openssl version

# jsoncpp 版本
dpkg -l libjsoncpp-dev | grep libjsoncpp-dev

# g++ 版本
g++ --version | head -1
```

## 编译

在项目根目录（`deepseek_face/`）下执行以下命令：

```bash
# 编译 main（人脸识别 + OCR 程序）
g++ main.cpp -o main `pkg-config --cflags --libs opencv4` -std=c++11 -lcurl -lcrypto -ljsoncpp

# 编译 deepseek_AS（DeepSeek AI 对话程序）
g++ deepseek_AS.cpp -o deepseek_AS -std=c++11 -lcurl -ljsoncpp
```

## 使用方法

### 1. 配置 API 密钥

使用前需在两个源文件中填入你自己的 API 密钥：

**main.cpp**（第 59–61 行）：
```cpp
std::string app_id = "你的百度_APP_ID";
std::string api_key = "你的百度_API_KEY";
std::string secret_key = "你的百度_SECRET_KEY";
```

**deepseek_AS.cpp**（第 45 行）：
```cpp
const std::string Authorization = "Authorization: Bearer 你的DeepSeek_API_KEY";
```

### 2. 运行程序

```bash
# 启动人脸识别摄像头
./main

# 使用 DeepSeek 分析文件
./deepseek_AS <文件路径> <你的问题>
# 示例：./deepseek_AS record.csv 请帮我总结这些数据
```

## 注意事项

- 系统需要连接摄像头以运行 `main` 程序
- Haar 级联文件路径默认为 `/usr/share/opencv4/haarcascades/haarcascade_frontalface_alt2.xml`，如果不在该路径，请修改 `main.cpp` 第 24 行
- 百度 AI API 和 DeepSeek API 均需要联网访问，请确保网络畅通
- 需要先在百度 AI 开放平台创建人脸库并注册用户，人脸搜索才能返回匹配结果
- 推荐在 Linux 环境下编译运行（Windows 下 OpenCV 和依赖配置较复杂）
