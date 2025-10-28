#include <iostream>
#include <string>
#include <unordered_set>
#include <bits/stdc++.h>
#include <regex>
#include <unistd.h>
#include <cstdio>
#include <cctype>

void echoCommand(const std::string & input);

void typeCommand(const std::string & input);

void pwdCommand(const std::string & input);

void cdCommand(const std::string & input);

std::string handleQuotes(const std::string & input, bool BBuffer, bool collapseSpaces = true);


int main() {

  while(true){
    // Flush after every std::cout / std:cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // TODO: Uncomment the code below to pass the first stage
    std::cout << "$ ";

    std::string input;
    std::getline(std::cin,input);



    if (input.starts_with("exit"))
      return 0;

    else if (input.starts_with("echo"))
      echoCommand(input);

    else if (input.starts_with("type"))
      typeCommand(input);
    
    else if (input == "pwd")
      pwdCommand(input);

    else if (input.starts_with("cd"))
      cdCommand(input);

    else{//Not builtin Command
      
      //Get PATH's
      std::string PATH;
      if (const char* p = std::getenv("PATH")){
        PATH = p;
      }else{
        PATH.clear();
      }

      //Handle different OS delimiters
      #ifdef _WIN32
        std::regex del(";");
      #else
        std::regex del(":");
      #endif

      std::sregex_token_iterator it(PATH.begin(),PATH.end(), del, -1);
      std::sregex_token_iterator end;

      // Extract command name respecting quotes
      size_t cmdEnd = 0;
      bool inQuote = false;
      char quoteChar = '\0';
      
      for (size_t i = 0; i < input.size(); ++i) {
        char ch = input[i];
        
        if (!inQuote && (ch == '\'' || ch == '\"')) {
          inQuote = true;
          quoteChar = ch;
        } else if (inQuote && ch == quoteChar) {
          inQuote = false;
          quoteChar = '\0';
        } else if (!inQuote && ch == ' ') {
          cmdEnd = i;
          break;
        }
      }
      
      if (cmdEnd == 0) cmdEnd = input.size();
      
      std::string cmdPart = input.substr(0, cmdEnd);
      const std::string name = handleQuotes(cmdPart, false, false); // Don't collapse spaces
      
      bool found = false;

        for (; it != end && !found; ++it){
          const std::string dir = it->str();
          if (dir.empty()) continue;

          std::filesystem::path cand = std::filesystem::path(dir) / name;

          #ifdef _WIN32//Windows system executable Search

          const std::vector<std::string> exts = { ".exe", ".bat", ".cmd", ".com"};
          if (std::filesystem::exists(cand) && cand.has_extension()){
            found = true;
            break;
          }
          for (const auto &e : exts){
            std::filesystem::path cand2 = cand;
            cand2 += e;
            if (std::filesystem::exists(cand2)) {
              found = true;
              break;
            }
          }
          
          #else//POSIX system executable Search
            if (std::filesystem::is_regular_file(cand) &&
          access(cand.string().c_str(), X_OK) == 0){
            found = true;
            break;
          }
          #endif
        }
        
        if (found){//command is executable

          // Build properly escaped command
          std::string cmd;
          
          // Properly escape the command name for shell execution
          if (name.find(' ') != std::string::npos || 
              name.find('"') != std::string::npos ||
              name.find('\'') != std::string::npos ||
              name.find('\\') != std::string::npos) {
            
            // Use double quotes and escape special chars inside
            cmd = "\"";
            for (char c : name) {
              if (c == '"' || c == '\\' || c == '$' || c == '`') {
                cmd += '\\';
              }
              cmd += c;
            }
            cmd += "\"";
          } else {
            cmd = name;
          }
          
          // Add arguments (already processed, quotes removed)
          if (cmdEnd < input.size()) {
            std::string args = input.substr(cmdEnd);
            std::string processedArgs = handleQuotes(args, false, false);
            cmd += processedArgs;
          }

          #ifdef _WIN32 //Windows execute
          FILE *pipe = _popen(cmd.c_str(), "r");
          if (!pipe){
            std::perror("_popen");
          } else{
            char buf[256];
            while (fgets(buf,sizeof(buf), pipe) != nullptr){
              std::cout << buf;
            }
            _pclose(pipe);
          }
          

          #else //POSIX execute
          FILE *pipe = popen(cmd.c_str(), "r");
          if (!pipe){
            std::perror("popen");
          } else {
            char buf[256];
            while (fgets(buf,sizeof(buf), pipe) != nullptr){
              std::cout << buf;
            }
            pclose(pipe);
          }

          #endif

        }else{//Command either not found or is not executable
          std::cout << name << ": command not found" << std::endl;
        }
    }
  }
  return 0;
}

std::string handleQuotes(const std::string & input, bool BBuffer, bool collapseSpaces){
  std::string buffer = (BBuffer ? input.substr(5) : input);
  std::string output;
  bool inSingleQuote = false;
  bool inDoubleQuote = false;
  bool collapsing = false;
  
  for (std::size_t i = 0; i < buffer.size(); ++i){
    char ch = buffer[i];

    //Handle Escape
    if (ch == '\\' && i + 1 < buffer.size() && !inSingleQuote){
      output.push_back(buffer[++i]);
      collapsing = false;
      continue;
    }

    //Handle single quote
    if (ch == '\'' && !inDoubleQuote){
      inSingleQuote = !inSingleQuote;
      collapsing = false;
      continue; // Skip the quote character itself
    }
    if (ch == '\"' && !inSingleQuote){
      inDoubleQuote = !inDoubleQuote;
      collapsing = false;
      continue;
    }
    //Handle spaces outside quotes (collapse consecutive spaces only if enabled)
    if (collapseSpaces && !inSingleQuote && !inDoubleQuote && std::isspace(static_cast<unsigned char>(ch))){
      if (!collapsing){
        output.push_back(' ');
        collapsing = true;
      }
      continue;
    }
    
    //Handle normal Characters (including spaces inside quotes)
    output.push_back(ch);
    collapsing = false;
  }
  return output;
}

void echoCommand(const std::string & input){
      std::string output = handleQuotes(input, true, true); // Enable space collapsing for echo
      std::cout << output << std::endl;
}

void typeCommand(const std::string & input){
  std::unordered_set<std::string> commands = {"echo","type","exit", "pwd"};

  if  (commands.contains(input.substr(5))){//Builtin Shell command
    std::cout << input.substr(5) << " is a shell builtin" << std::endl;

  }else{
    //Get PATH's
    std::string PATH;
    if (const char* p = std::getenv("PATH")){
      PATH = p;
    }else{
      PATH.clear();
    }

    #ifdef _WIN32
      std::regex del(";");
    #else
      std::regex del(":");
    #endif

    std::sregex_token_iterator it(PATH.begin(),PATH.end(), del, -1);
    std::sregex_token_iterator end;
    const std::string name = input.substr(5);
    bool found = false;

    for (; it != end && !found; ++it){
      const std::string dir = it->str();
      if (dir.empty()) continue;

      std::filesystem::path cand = std::filesystem::path(dir) / name;

      #ifdef _WIN32//Windows system

      const std::vector<std::string> exts = { ".exe", ".bat", ".cmd", ".com"};
      if (std::filesystem::exists(cand) && cand.has_extension()){
        std::cout << name << " is " << cand.string() << std::endl;
        found = true;
        break;
      }
      for (const auto &e : exts){
        std::filesystem::path cand2 = cand;
        cand2 += e;
        if (std::filesystem::exists(cand2)) {
          std::cout << name << "is " << cand2.string() << std::endl;
          found = true;
          break;
        }
      }
      #else//POSIX system
        if (std::filesystem::is_regular_file(cand) &&
      access(cand.string().c_str(), X_OK) == 0){
        std::cout << name << " is " << cand.string() << std::endl;
        found = true;
        break;
      }
      #endif
    }
    if (!found){//Command not found in path
        std::cout << name << ": not found" << std::endl;
    }
  }
}

void pwdCommand(const std::string & input){
  char cwd[FILENAME_MAX];
  getcwd(cwd, sizeof(cwd));
  std::cout << std::string(cwd) << std::endl;
}

void cdCommand(const std::string & input){
  std::string newPath = input.substr(3);
      
      if (newPath == "~"){
        chdir(std::getenv("HOME"));
      }
      //Validate Path
      else if (std::filesystem::exists(std::filesystem::path(newPath))){
        chdir(newPath.c_str());
      }else {//Invalid Path
        std::cout << "cd: " << newPath << ": No such file or directory" << std::endl;
      }
}
