#include "index.hpp"
#include <algorithm>
#include <jsoncpp/json/json.h>

namespace ns_searcher {
class Searcher {
  public:
    Searcher() {}
    ~Searcher() {}
    void InitSearcher(const std::string &input) {
        // 1.获取或者创建index对象
        index = ns_index::Index::GetInstance();
        std::cout << "获取Index单例成功..." << std::endl;
        // 2.根据index对象建立索引
        index->BuildIndex(input);
        std::cout << "获取索引成功..." << std::endl;
    }
    // query:搜索关键字
    // json_string:返回给用户浏览器的搜索结果
    void Search(const std::string &query, std::string *json_string) {
        // 1.[分词]：对我们的query进行按照searcher的要求进行分词
        std::vector<std::string> words;
        ns_util::JiebaUtil::CutString(query, &words);
        // 2.[触发]：根据分词的各个“词”，进行index查找
        ns_index::InvertedList inverted_list_all;
        for (std::string word : words) {
            boost::to_lower(word);
            ns_index::InvertedList *inverted_list = index->GetInvertedList(word);
            if (inverted_list == nullptr) {
                continue;
            }
            inverted_list_all.insert(inverted_list_all.end(), inverted_list->begin(), inverted_list->end());
        }
        // 3.[合并排序]：汇总查找结果，按照相关性降序排序
        std::sort(inverted_list_all.begin(), inverted_list_all.end(), [](const ns_index::InvertedElem &e1, const ns_index::InvertedElem &e2) {
            return e1.weight > e2.weight;
        });
        // 4.[构建]：根据查找出来的结果，构建json串 -- jsoncpp
        Json::Value root;
        for (auto &item : inverted_list_all) {
            ns_index::DocInfo *doc = index->GetForwardIndex(item.doc_id);
            if (doc == nullptr) {
                continue;
            }
            Json::Value elem;
            elem["title"] = doc->title;
            elem["desc"] = GetDesc(doc->content, item.word);
            elem["url"] = doc->url;
            root.append(elem);
        }
        Json::StyledWriter writer;
        *json_string = writer.write(root);
    }

    std::string GetDesc(const std::string &html_content, const std::string &word) {
        const std::size_t prev_step = 50;
        const std::size_t next_step = 50;
        auto iter = std::search(html_content.begin(), html_content.end(), word.begin(), word.end(), [](int x, int y) {
            return std::tolower(x) == std::tolower(y);
        });
        if (iter == html_content.end()) {
            return "NONE";
        }
        std::size_t pos = std::distance(html_content.begin(), iter);
        std::size_t start = 0;
        std::size_t end = html_content.size() - 1;
        if (pos > start + prev_step)
            start = pos - prev_step;
        if (pos + next_step < end)
            end = pos + next_step;
        return html_content.substr(start, end - start);
    }

  private:
    ns_index::Index *index;
};
} // namespace ns_searcher