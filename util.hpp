#pragma once

#include "cppjieba/Jieba.hpp"

#include <boost/algorithm/string.hpp>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace ns_util {

class FileUtil {
  public:
    static bool ReadFile(const std::string &file_path, std::string *out) {
        std::ifstream in(file_path, std::ios::in);
        if (!in.is_open()) {
            std::cerr << "open file " << file_path << " error" << std::endl;
            return false;
        }
        std::string line;
        while (std::getline(in, line)) {
            *out += line;
        }
        in.close();
        return true;
    }

    static bool ParseTitle(const std::string &file, std::string *title) {
        std::size_t begin = file.find("<title>");
        if (begin == std::string::npos) {
            return false;
        }
        std::size_t end = file.find("</title>");
        if (end == std::string::npos) {
            return false;
        }
        begin += std::string("<title>").size();
        if (begin > end) {
            return false;
        }
        *title = file.substr(begin, end - begin);
        return true;
    }

    static bool ParseContent(const std::string &file, std::string *content) {
        enum status {
            LABLE,
            CONTENT
        };
        enum status s = LABLE;
        for (char c : file) {
            switch (s) {
            case LABLE:
                if (c == '>')
                    s = CONTENT;
                break;
            case CONTENT:
                if (c == '<')
                    s = LABLE;
                else {
                    if (c == '\n')
                        c = ' ';
                    content->push_back(c);
                }
                break;
            default:
                break;
            }
        }
        return true;
    }

    static bool ParseUrl(const std::string &file_path, std::string *url) {
        std::string url_head = "https://www.boost.org/doc/libs/1_90_0/doc/html/";
        std::string url_tail = file_path.substr(std::string("data/input/").size());
        *url = url_head + url_tail;
        return true;
    }
};

class StringUtil {
  public:
    // 字符串切分
    static void CutString(const std::string &target, std::vector<std::string> *out, const std::string &sep) {
        boost::split(*out, target, boost::is_any_of(sep), boost::token_compress_on);
    }
};

const char *const DICT_PATH = "./dict/jieba.dict.utf8";
const char *const HMM_PATH = "./dict/hmm_model.utf8";
const char *const USER_DICT_PATH = "./dict/user.dict.utf8";
const char *const IDF_PATH = "./dict/idf.utf8";
const char *const STOP_WORD_PATH = "./dict/stop_words.utf8";

class JiebaUtil {
  public:
    
    static void CutString(const std::string &src, std::vector<std::string> *out) {
        jieba.CutForSearch(src, *out);
    }

  private:
    static cppjieba::Jieba jieba;
};

cppjieba::Jieba JiebaUtil::jieba(DICT_PATH, HMM_PATH, USER_DICT_PATH, IDF_PATH, STOP_WORD_PATH);

} // namespace ns_util