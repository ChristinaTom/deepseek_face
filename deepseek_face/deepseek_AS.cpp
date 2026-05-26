#include <iostream>
#include <fstream>
#include <string>
#include <iterator>
#include <curl/curl.h>
#include <sstream>
#include <jsoncpp/json/json.h>
#include <ctime>

using namespace std;

size_t WriteCallback(void *content, size_t size, size_t nmemb, void *userp){
	((std::stringstream *)userp)->write((char *)content,size*nmemb);
	return size*nmemb;
}

int main(int argc, char* argv[]){
	if(argc<3){
		return 1;
	}

	std::string filePath(argv[1]);
	std::string question(argv[2]);

	std::ifstream recordFile(filePath.c_str());
	if(!recordFile) {
		cout << "File open faild!" << endl;
		return 1;
	}

	std::string content((std::istreambuf_iterator<char>(recordFile)),std::istreambuf_iterator<char>());

	cout << content << endl;

	recordFile.close();

	CURL * curl = curl_easy_init();
	if(!curl){
		cout << "Curl init faild!" << endl;
		return 1;
	}

	const std::string url = "https://api.deepseek.com/chat/completions";
	const std::string type = "Content-Type: application/json";
	const std::string Authorization = "Authorization: Bearer ["YOUR_API_KEY_HERE"]";

	struct curl_slist * headers = nullptr;
	headers = curl_slist_append(headers,type.c_str());
	headers = curl_slist_append(headers,Authorization.c_str());

	Json::Value request_body;
	request_body["model"] = "deepseek-chat";
	request_body["stream"] = false;

	Json::Value system_msg;
	system_msg["role"] = "system";
	system_msg["content"] = "You are a helpful assistant.";

	Json::Value user_msg;
	std::string prompt = content+" "+question;
	user_msg["role"] = "user";
	user_msg["content"] = prompt.c_str();

	Json::Value messages(Json::arrayValue);
	messages.append(system_msg);
	messages.append(user_msg);

	request_body["messages"] = messages;

	Json::FastWriter writer;
	std::string post_data = writer.write(request_body);

	std::stringstream response_stream;

	curl_easy_setopt(curl,CURLOPT_URL,url.c_str());
	curl_easy_setopt(curl,CURLOPT_HTTPHEADER,headers);
	curl_easy_setopt(curl,CURLOPT_POSTFIELDS,post_data.c_str());
	curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,WriteCallback);
	curl_easy_setopt(curl,CURLOPT_WRITEDATA,&response_stream);

	CURLcode res = curl_easy_perform(curl);
	if(res != CURLE_OK){
		cout << "Curl perform faild!" << endl;
		curl_easy_cleanup(curl);
		return 1;
	}

	cout << "response_stream:" << response_stream.str() <<endl;

	Json::Value reponse_json;
	Json::CharReaderBuilder reader;
	std::string errs;
	if(!Json::parseFromStream(reader,response_stream,&reponse_json,&errs)){
		std::cerr << "Faild to parse Jsonn:" << errs <<endl;
		curl_easy_cleanup(curl);
		return 1;
	}

	if(reponse_json.isMember("error")){
		std::cerr << "API Error:" << reponse_json["error"]["message"].asString() <<endl;
		curl_easy_cleanup(curl);
		return 1;
	}

	if(reponse_json.isMember("choices") && !reponse_json["choices"].empty()){
		Json::Value reponse_message = reponse_json["choices"][0]["message"];
		std::string role = reponse_message["role"].asString();
		std::string answer = reponse_message["content"].asString();

		cout << "Role" << role << endl;
		cout << "Content" << answer << endl;

		// 写入report.txt
		std::ofstream reportFile("report.txt");
		if(reportFile.is_open()){
			reportFile << answer;
			reportFile.close();
		}else{
			cout << "Report file open faild!" << endl;
		}

		// 写入record.csv: 时间, 文件, �?�?, 回答
		std::ofstream csvFile("record.csv", std::ios::app);
		if(csvFile.is_open()){
			time_t now = time(NULL);
			tm *local_time = localtime(&now);
			char time_buf[64];
			strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", local_time);

			// CSV格式: 时间�?, 源文�?, �?�?, AI回答
			csvFile << "\"" << time_buf << "\",\""
			        << filePath << "\",\""
			        << question << "\",\""
			        << answer << "\"" << endl;
			csvFile.close();
			cout << "CSV record written to record.csv" << endl;
		}else{
			cout << "CSV file open faild!" << endl;
		}
	}else{
		std::cerr << "Unexpected reponse format!" <<endl;
	}


	curl_slist_free_all(headers);
	curl_easy_cleanup(curl);

	return 0;
}
