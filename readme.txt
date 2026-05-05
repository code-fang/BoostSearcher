BoostSearcher 说明文档
======================

一、项目简介
------------

BoostSearcher 是一个针对 Boost 官方 HTML 文档实现的本地搜索引擎项目。项目会先把 data/input 目录下的 Boost HTML 文档解析成统一格式的文本文件，再基于该文本文件建立正排索引和倒排索引，最后通过命令行或 HTTP 服务提供搜索能力。

整体流程如下：

    Boost HTML 文档
        -> parser 解析标题、正文、URL
        -> data/output/raw.txt
        -> Index 建立正排索引和倒排索引
        -> Searcher 执行查询、排序、摘要生成
        -> server 命令行查询 / httpserver Web 查询


二、目录结构
------------

    parser.cc               HTML 文档解析程序，生成 data/output/raw.txt
    util.hpp                文件读取、HTML 内容解析、字符串切分、cppjieba 分词工具
    index.hpp               正排索引和倒排索引的构建与查询
    searcher.hpp            搜索器封装，负责分词、触发倒排索引、排序、生成 JSON
    server.cc               命令行搜索服务
    http_server.cc          HTTP 搜索服务，基于 cpp-httplib
    Makefile                编译 parser、server、httpserver 的脚本
    wwwroot/index.html      前端搜索页面
    data/input/             Boost HTML 原始文档
    data/output/raw.txt     parser 生成的中间数据文件
    cppjieba-master/        第三方中文分词库 cppjieba
    cpp-httplib-master/     第三方单头文件 HTTP 库 cpp-httplib


三、核心模块
------------

1. parser.cc

parser 是离线预处理模块，主要负责把 Boost HTML 文档转换成更适合建立索引的纯文本数据。

主要步骤：

    1. 递归遍历 data/input/ 下所有 .html 文件。
    2. 读取每个 HTML 文件内容。
    3. 从 <title>...</title> 中解析文档标题。
    4. 去除 HTML 标签，提取正文文本。
    5. 根据本地文件路径拼接 Boost 官方文档 URL。
    6. 将 title、content、url 以 '\3' 作为分隔符写入 data/output/raw.txt。

输出格式：

    title\3content\3url\n

其中 '\3' 是不可见控制字符，用来避免和普通文本中的空格、逗号等字符冲突。


2. util.hpp

util.hpp 放置项目通用工具函数。

FileUtil：

    ReadFile()
        读取文件内容到字符串。

    ParseTitle()
        解析 HTML 标题。

    ParseContent()
        简单状态机去除 HTML 标签，保留正文内容。

    ParseUrl()
        将 data/input 下的本地路径映射为 Boost 官方文档 URL。

StringUtil：

    CutString()
        使用 boost::split 按指定分隔符切分字符串。

JiebaUtil：

    CutString()
        使用 cppjieba::Jieba::CutForSearch 对查询词、标题和正文进行搜索模式分词。


3. index.hpp

index.hpp 是搜索引擎的核心索引模块，定义在 ns_index 命名空间中。

主要数据结构：

    DocInfo
        一篇文档的正排信息，包括 title、content、url、doc_id。

    InvertedElem
        倒排索引中的一个元素，包括 doc_id、word、weight。

    InvertedList
        某个关键词对应的一组 InvertedElem。

    Index
        单例索引类，内部维护正排索引和倒排索引。

正排索引：

    std::vector<DocInfo> forward_index;

正排索引用 doc_id 作为数组下标，可以根据 doc_id 快速找到文档标题、正文和 URL。

倒排索引：

    std::unordered_map<std::string, InvertedList> inverted_index;

倒排索引用关键词作为 key，value 是包含该关键词的文档列表。

权重计算：

    weight = 10 * title_cnt + content_cnt

标题中出现的词权重更高，正文中出现的词权重较低。


4. searcher.hpp

Searcher 是面向查询流程的封装层。

初始化流程：

    Searcher::InitSearcher(input)
        -> 获取 Index 单例
        -> 调用 Index::BuildIndex(input)
        -> 建立正排索引和倒排索引

搜索流程：

    Searcher::Search(query, json_string)
        -> 使用 cppjieba 对 query 分词
        -> 根据每个分词查倒排索引
        -> 合并多个倒排拉链
        -> 按 weight 降序排序
        -> 根据 doc_id 回查正排索引
        -> 生成 title、desc、url 三个字段
        -> 使用 jsoncpp 序列化为 JSON 字符串

摘要生成：

    GetDesc(content, word)

会在正文中查找关键词，并截取关键词前后约 50 个字符作为搜索结果摘要。如果正文中找不到该词，则返回 "NONE"。


5. server.cc

server 是命令行版本搜索入口。

运行后会：

    1. 加载 data/output/raw.txt 并建立索引。
    2. 循环提示用户输入搜索关键词。
    3. 输出 JSON 格式搜索结果。


6. http_server.cc

httpserver 是 Web 版本搜索入口，基于 cpp-httplib。

服务行为：

    1. 启动时加载 data/output/raw.txt 并建立索引。
    2. 将 ./wwwroot 设置为静态资源目录。
    3. 监听 0.0.0.0:8081。
    4. 提供 GET /s?word=xxx 搜索接口。
    5. 返回 application/json 格式的搜索结果。

接口示例：

    http://127.0.0.1:8081/s?word=asio

返回 JSON 数组，每个元素包含：

    title   文档标题
    desc    搜索摘要
    url     Boost 官方文档链接


7. wwwroot/index.html

前端页面提供一个简单搜索框。

主要功能：

    1. 输入关键词后点击搜索按钮。
    2. 通过 AJAX 请求 /s?word=关键词。
    3. 将返回的 JSON 渲染为结果列表。
    4. 每条结果显示标题、摘要和 URL。
    5. 支持回车触发搜索。
    6. 包含空输入、加载中、请求失败、无结果等提示。


四、构建与运行
--------------

项目当前 Makefile 目标：

    make parser
    make server
    make httpserver
    make all
    make clean

Makefile 中的编译命令如下：

    g++ -o parser parser.cc -lboost_system -lboost_filesystem
    g++ -o server server.cc -ljsoncpp
    g++ -o httpserver http_server.cc -ljsoncpp -lpthread

实际编译时需要注意：

    1. parser 依赖 Boost.Filesystem 和 Boost.System。
    2. server/httpserver 依赖 jsoncpp。
    3. searcher.hpp -> index.hpp -> util.hpp 会包含 cppjieba/Jieba.hpp。
    4. 当前 cppjieba 头文件位于 cppjieba-master/include/cppjieba/Jieba.hpp。
    5. 如果系统没有配置 include 搜索路径，需要给 g++ 添加：

        -Icppjieba-master/include

    6. util.hpp 中 cppjieba 词典路径写为 ./dict/...，而项目实际词典在 cppjieba-master/dict/。
       运行前需要保证当前工作目录下存在 dict 目录，或者将代码中的词典路径改为 cppjieba-master/dict/...。

一种手动编译方式示例：

    g++ -o parser parser.cc -lboost_system -lboost_filesystem
    g++ -o server server.cc -Icppjieba-master/include -ljsoncpp
    g++ -o httpserver http_server.cc -Icppjieba-master/include -ljsoncpp -lpthread


五、使用步骤
------------

1. 生成 raw.txt

    ./parser

parser 会遍历 data/input 下的 HTML 文件，并生成：

    data/output/raw.txt

如果 raw.txt 已经存在，并且 data/input 没有变化，可以不重复执行 parser。

2. 命令行搜索

    ./server

输入关键词后，程序会输出 JSON 搜索结果。

示例关键词：

    asio
    vector
    lexical_cast

3. Web 搜索

    ./httpserver

浏览器访问：

    http://127.0.0.1:8081/

接口访问：

    http://127.0.0.1:8081/s?word=asio


六、索引构建流程
----------------

Index::BuildIndex(input) 会逐行读取 raw.txt。

每一行代表一篇文档：

    title\3content\3url

构建正排索引：

    1. 按 '\3' 切分出 title、content、url。
    2. 自动生成 doc_id。
    3. 将 DocInfo 插入 forward_index。

构建倒排索引：

    1. 对标题和正文进行分词。
    2. 统计每个词在标题和正文中的出现次数。
    3. 根据词频计算权重。
    4. 将关键词映射到对应文档 doc_id。


七、查询流程
------------

用户输入 query 后：

    1. Searcher 使用 cppjieba 对 query 进行分词。
    2. 对每个分词统一转成小写。
    3. 在倒排索引中查找该词对应的 InvertedList。
    4. 合并所有命中的倒排拉链。
    5. 按 weight 降序排序。
    6. 使用 doc_id 查询正排索引，拿到 title、content、url。
    7. 从 content 中提取摘要 desc。
    8. 组装 JSON 返回给命令行或浏览器。


八、第三方库
------------

1. Boost

    parser.cc 使用 boost::filesystem 递归遍历 HTML 文件。
    util.hpp 使用 boost::split 进行字符串切分。
    index.hpp/searcher.hpp 使用 boost::to_lower 统一大小写。

2. cppjieba

    用于中文分词和搜索模式分词。
    项目中的 Boost 文档主体以英文为主，但 cppjieba 也可以处理混合文本。

3. jsoncpp

    用于将搜索结果序列化为 JSON。

4. cpp-httplib

    单头文件 HTTP 库，用于实现 httpserver。

5. jQuery

    前端页面通过 jQuery 发起 AJAX 请求并渲染结果。


九、实现亮点
------------

1. 离线构建索引，在线查询速度更快。
2. 使用正排索引保存完整文档信息，方便通过 doc_id 回查详情。
3. 使用倒排索引从关键词快速定位候选文档。
4. 对标题和正文赋予不同权重，使标题命中的文档排名更靠前。
5. HTTP 服务和静态页面集成，既可以命令行调试，也可以浏览器体验。
6. 使用 cpp-httplib 和 jsoncpp，服务端实现较轻量。


十、注意事项
------------

1. 当前项目更适合在 Linux/g++ 环境下编译运行。
2. data/input 目录文件数量很多，parser 首次解析可能需要一定时间。
3. raw.txt 是中间文件，如果 input 文档更新，需要重新运行 parser。
4. 当前搜索结果没有去重；多个 query 分词命中同一文档时，该文档可能重复出现在结果中。
5. index.hpp 中正文分词处当前代码使用的是 doc.title：

        ns_util::JiebaUtil::CutString(doc.title, &content_words);

    从意图上看，这里更可能应该使用 doc.content。保持当前代码不变时，倒排索引主要受标题影响，正文权重统计不完整。

6. util.hpp 中词典路径使用 ./dict/...，但项目实际词典目录是 cppjieba-master/dict/。运行前需要保证路径一致。
7. http_server.cc 中错误响应的 Content-Type 写成了 "text/plain: chatset=utf-8"，从语义上更常见的写法是 "text/plain; charset=utf-8"。
8. wwwroot/index.html 中部分中文注释和显示文本可能存在编码显示问题，建议统一保存为 UTF-8。


十一、接口示例
--------------

请求：

    GET /s?word=asio

响应示例：

    [
        {
            "title": "Boost.Asio",
            "desc": "...asio...",
            "url": "https://www.boost.org/doc/libs/1_90_0/doc/html/boost_asio.html"
        }
    ]


十二、整体调用关系
------------------

离线解析：

    main(parser.cc)
        -> EnumFile
        -> ParseHtml
        -> FileUtil::ReadFile
        -> FileUtil::ParseTitle
        -> FileUtil::ParseContent
        -> FileUtil::ParseUrl
        -> SaveHtml
        -> data/output/raw.txt

索引构建：

    Searcher::InitSearcher
        -> Index::GetInstance
        -> Index::BuildIndex
        -> Index::BuildForwardIndex
        -> Index::BuildInvertedIndex
        -> JiebaUtil::CutString

命令行查询：

    main(server.cc)
        -> Searcher::Search
        -> Index::GetInvertedList
        -> Index::GetForwardIndex
        -> Searcher::GetDesc
        -> Json::StyledWriter

HTTP 查询：

    main(http_server.cc)
        -> httplib::Server
        -> GET /s
        -> Searcher::Search
        -> Response::set_content

