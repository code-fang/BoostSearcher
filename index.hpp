#pragma once

#include "util.hpp"

#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace ns_index {

struct DocInfo {
    std::string title;   // 文档标题
    std::string content; // 文档内容
    std::string url;     // 文档url
    int doc_id;          // 文档的ID
};

struct InvertedElem {
    int doc_id;
    std::string word;
    int weight;
};

// 倒排拉链
typedef std::vector<InvertedElem> InvertedList;

class Index {
  public:
    ~Index() {}
    // 根据doc_id找到文档内容
    DocInfo *GetForwardIndex(uint64_t doc_id) {
        if (doc_id >= forward_index.size()) {
            std::cerr << "doc_id out range, error !" << std::endl;
            return nullptr;
        }
        return &forward_index[doc_id];
    }
    // 根据关键字string，获得倒排拉链
    InvertedList *GetInvertedList(const std::string &word) {
        auto iter = inverted_index.find(word);
        if (iter == inverted_index.end()) {
            std::cerr << word << " have no InvertedList" << std::endl;
            return nullptr;
        }
        return &(iter->second);
    }
    // 根据去标签、格式化之后的文档 raw.txt，构建正排和倒排索引
    bool BuildIndex(const std::string &input) {
        std::ifstream in(input, std::ios::in | std::ios::binary);
        if (!in.is_open()) {
            std::cerr << "sorry, " << input << " open error" << std::endl;
            return false;
        }
        std::string line;
        int count = 0;
        while (std::getline(in, line)) {
            DocInfo *doc = BuildForwardIndex(line);
            if (doc == nullptr) {
                std::cerr << "build " << line << " error" << std::endl;
                continue;
            }
            BuildInvertedIndex(*doc);
            count++;
            if (count % 500 == 0) {
                std::cout << "当前已经建立的索引文档： " << count << std::endl;
            }
        }
        return true;
    }

    // 单例模式创建
    static Index *GetInstance() {
        mtx.lock();
        if (instance == nullptr) {
            instance = new Index();
        }
        mtx.unlock();
        return instance;
    }

  private:
    // Index设计为单例模式
    Index() {}
    Index(const Index &) = delete;
    Index &operator=(const Index &) = delete;
    static Index *instance;
    static std::mutex mtx;

    // 正排索引的数据结构用数组，数组下标作为文档ID
    std::vector<DocInfo> forward_index; // 正排索引
    // 倒排索引：一个关键字与一组（一个或多个）InvertedElem对应
    std::unordered_map<std::string, InvertedList> inverted_index; // 倒排索引

    // 形成正排索引
    DocInfo *BuildForwardIndex(const std::string &line) {
        // 1.解析line，字符串切分
        // line->title content url
        std::vector<std::string> results;
        const std::string sep = "\3";
        ns_util::StringUtil::CutString(line, &results, sep);
        if (results.size() != 3) {
            return nullptr;
        }
        // 2.字符串进行填充到DocInfo
        DocInfo doc;
        doc.title = results[0];
        doc.content = results[1];
        doc.url = results[2];
        doc.doc_id = forward_index.size();
        // 3.插入到正排索引的vector
        forward_index.push_back(std::move(doc));
        return &forward_index.back();
    }

    bool BuildInvertedIndex(const DocInfo &doc) {

        // 1.统计词频
        struct word_cnt {
            int title_cnt;
            int content_cnt;
            word_cnt() : title_cnt(0), content_cnt(0) {}
        }; // 存放单词与其在标题和正文中出现的频率
        std::unordered_map<std::string, word_cnt> word_map; // 暂存词频的映射表
        // 对标题进行分词
        std::vector<std::string> title_words;
        ns_util::JiebaUtil::CutString(doc.title, &title_words);
        // 对标题进行词频统计
        for (auto s : title_words) {
            boost::to_lower(s); // 统一转为小写
            word_map[s].title_cnt++;
        }
        // 对正文进行分词
        std::vector<std::string> content_words;
        ns_util::JiebaUtil::CutString(doc.title, &content_words);
        // 对正文进行词频统计
        for (auto s : content_words) {
            boost::to_lower(s); // 统一转为小写
            word_map[s].content_cnt++;
        }

        // 2.构建倒排拉链
        for (auto &word_pair : word_map) {
            InvertedElem item;
            item.doc_id = doc.doc_id;
            item.word = word_pair.first;
            item.weight = 10 * word_pair.second.title_cnt + word_pair.second.content_cnt;
            InvertedList &inverted_list = inverted_index[word_pair.first];
            inverted_list.push_back(std::move(item));
        }

        return true;
    }
};

Index *Index::instance = nullptr;
std::mutex Index::mtx;

} // namespace ns_index