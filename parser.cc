#include "util.hpp"
#include <boost/filesystem.hpp>
#include <iostream>
#include <string>
#include <vector>

// 是⼀个⽬录，下⾯存放所有的 html ⽹⻚
const std::string src_path = "data/input/";
const std::string output = "data/output/raw.txt";

typedef struct DocInfo {
    std::string title;   // ⽂档的标题
    std::string content; // ⽂档内容
    std::string url;     // 该⽂档在官⽹中的url
} DocInfo_t;

// const &: 输⼊
// *: 输出
// &：输⼊输出
bool EnumFile(const std::string &src_path, std::vector<std::string> *files_list) {
    namespace fs = boost::filesystem;
    fs::path root_path(src_path);
    if (!fs::exists(root_path)) {
        std::cerr << src_path << " not exists" << std::endl;
        return false;
    }
    // 定义一个空的迭代器，用来判断递归结束
    fs::recursive_directory_iterator end;
    for (fs::recursive_directory_iterator iter(root_path); iter != end; iter++) {
        if (!fs::is_regular_file(*iter)) {
            continue;
        }
        if (iter->path().extension() != ".html") {
            continue;
        }
        // 当前文件就是一个以.html为结尾的普通文件
        files_list->push_back(iter->path().string());
    }
    return true;
}

bool ParseHtml(const std::vector<std::string> &files_list, std::vector<DocInfo_t> *results) {
    for (const std::string &file : files_list) {
        // 1.读取文件
        std::string result;
        if (!ns_util::FileUtil::ReadFile(file, &result)) {
            continue;
        }
        // 2.解析文件，提取title
        DocInfo_t doc;
        if (!ns_util::FileUtil::ParseTitle(result, &doc.title)) {
            continue;
        }
        // 3.解析文件，提取content
        if (!ns_util::FileUtil::ParseContent(result, &doc.content)) {
            continue;
        }
        // 4.解析指定的文件路径，构建url
        if (!ns_util::FileUtil::ParseUrl(file, &doc.url)) {
            continue;
        }
        // 完成了所有的解析操作，将doc放入result
        results->push_back(std::move(doc));
    }
    return true;
}

bool SaveHtml(const std::vector<DocInfo_t> &results, const std::string &output) {
    std::ofstream out(output, std::ios::out | std::ios::binary);
    if (!out.is_open()) {
        std::cerr << "open " << output << " failed!" << std::endl;
        return false;
    }
    for (auto &item : results) {
        std::string out_string;
        out_string = item.title;
        out_string += '\3';
        out_string += item.content;
        out_string += '\3';
        out_string += item.url;
        out_string += '\n';
        out.write(out_string.c_str(), out_string.size());
    }
    out.close();
    return true;
}

int main() {
    std::vector<std::string> files_list;

    // 第⼀步: 递归式的把每个html⽂件名带路径，保存到files_list中，⽅便后期进⾏⼀个⼀个的⽂件进⾏读取
    if (!EnumFile(src_path, &files_list)) {
        std::cerr << "enum file name error!" << std::endl;
        return 1;
    }

    // 第⼆步: 按照files_list读取每个⽂件的内容，并进⾏解析
    std::vector<DocInfo_t> results;
    if (!ParseHtml(files_list, &results)) {
        std::cerr << "parse html error" << std::endl;
        return 2;
    }

    // 第三步: 把解析完毕的各个⽂件内容，写⼊到output,按照\3作为每个⽂档的分割符
    if (!SaveHtml(results, output)) {
        std::cerr << "sava html error" << std::endl;
        return 3;
    }
    return 0;
}
