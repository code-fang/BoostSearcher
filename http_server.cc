#include "cpp-httplib-master/httplib.h"
#include "searcher.hpp"

const std::string root_path = "./wwwroot";
const std::string input = "data/output/raw.txt";

int main() {
    ns_searcher::Searcher search;
    search.InitSearcher(input);

    httplib::Server svr;
    svr.set_base_dir(root_path.c_str());
    svr.Get("/s",[&search](const httplib::Request & req,httplib::Response& rsp){
        if(!req.has_param("word")){
            rsp.set_content("search word must have!","text/plain: chatset=utf-8");
            return;
        }
        std::string word = req.get_param_value("word");
        std::cout << "user are searching " << word << std::endl;
        std::string json_string;
        search.Search(word,&json_string);
        rsp.set_content(json_string,"application/json");
    });

    svr.listen("0.0.0.0",8081);

    return 0;
}