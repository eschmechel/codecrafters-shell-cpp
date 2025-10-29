#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <unistd.h>
#include <charconv>

void REPL();

//Helper Functions

bool properExit(const std::string & command, std::vector<std::string> args);

bool specialChar(char c);

bool isBuiltin(const std::string & command);

bool fileExists(const std::string &path);

std::string existsInPath(const std::string &command);

std::string escapeShellArg(const std::string &arg);

std::vector<std::string> parseTokens(const std::string &);

std::string existsInPath(const std::string &command);


//Builtin Helpers
void pwd(const std::vector<std::string> &vargs);

void cd(const std::vector<std::string> &vargs);

void type(const std::vector<std::string> &vargs);


int main() {
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  REPL();
  return 0;
}

void REPL(){
  std::string input;
  std::cout << "$ ";
  getline(std::cin, input);

  std::vector<std::string> tokenVec = parseTokens(input);

  if (tokenVec.empty()){//space pressed
    REPL();
    return;
  }
  
  std::string command = tokenVec[0];
  std::vector<std::string> vargs;
  for (size_t i = 1; i < tokenVec.size(); i++)
    vargs.push_back(tokenVec[i]);

  if (properExit(command,vargs)){}
    //wont reach but 

  else if (command == "echo"){
    for (std::string arg: vargs){
      std::cout << arg << " ";
    }
    std::cout << std::endl;
  }

  else if (command == "pwd"){
    pwd(vargs);
  }

  else if (command == "cd"){
    cd(vargs);
  }

  else if (command == "type"){
    type(vargs);
  }

  else{
    std::string foundPath = existsInPath(command);
    if (!foundPath.empty()){
      std::string fullCommand = escapeShellArg(command);
      for (const std::string &arg : vargs){
        fullCommand += " " + escapeShellArg(arg);
      }
      system(fullCommand.c_str());
    }
    else{
      std::cout << command << ": command not found" << std::endl;
    }
  }
  REPL();

//end of REPL
}

void pwd(const std::vector<std::string> &vargs){
  const size_t size = 256;
  char buffer[size];
  if (getcwd(buffer, size) != NULL && vargs.size() == 0){
    std::cout << buffer << std::endl;
  } else if (vargs.size() >= 1){
    std::cout << "pwd: expected 0 arguments; got " << vargs.size() << std::endl;
  }else{
    std::cerr << "Error getting current working directory" << std::endl;
  }
}

void cd(const std::vector<std::string> &vargs){
  if (vargs.size() == 1)
    {
      std::string path = vargs[0];
      if (path == "~")
      {
        const char *home = std::getenv("HOME");
        if (home != nullptr)
        {
          path = home;
        }
        else
        {
          std::cout << "cd: HOME environment variable not set" << std::endl;
          REPL();
          return;
        }
      }
      // Try to change directory
      if (chdir(path.c_str()) == 0)
      {
      }
      else
      {
        std::cout << "cd: " << vargs[0] << ": No such file or directory" << std::endl;
      }
    }
    else if (vargs.size() == 0)
    {
      const char *home = std::getenv("HOME"); // default home
      if (home != nullptr)
      {
        chdir(home);
      }
    }
    else
    {
      std::cout << "cd: too many arguments" << std::endl;
    }
}

void type(const std::vector<std::string> &vargs){
  if (vargs.size() > 0){
    std::string wantedCommand = vargs[0];

    if (isBuiltin(wantedCommand)){
      std::cout << wantedCommand << " is a shell builtin" << std::endl;
    }
    else{//check path

      std::string foundPath = existsInPath(wantedCommand);

      if (!foundPath.empty()){//Path exec
        std::cout << wantedCommand << " is " << foundPath << std::endl;
      }
      else{
        std::cout << wantedCommand << ": not found" << std::endl;
      }
    }

  }
}


std::vector<std::string> splitPaths(const std::string &path){//split PathEnv using OS delimiters

  std::vector<std::string> output;
  std::stringstream ss(path);
  std::string dir;

  #ifdef _WIN32
    char delim = ';';
  #else
    char delim = ':';
  #endif
  while (std::getline(ss, dir, delim)){
    output.push_back(dir);
  }
  return output;
}
std::vector<std::string> parseTokens(const std::string &input){

  std::vector<std::string> outputTokens;
  std::string tokenBuffer = "";

  bool insideSingleQuotes = false;
  bool insideDoubleQuotes = false;
  bool escaped = false;

  for(size_t i = 0; i < input.length(); i++){
    char c = input[i];
    if (escaped){//previous char backslash
      tokenBuffer += c;
      escaped = false;
    }
    else if (c == '\\'){

      if (insideSingleQuotes){//inside singleQuotes backslash is literal
        tokenBuffer += c;
      }
      else if (insideDoubleQuotes){
        if (i+1 < input.length()){
          char next_char = input[i+1];

          //Special Character
          if (specialChar(next_char)){
            escaped = true;
          }
          else{//Normal Char
            tokenBuffer += c;
          }
        }
        else{//Backlash at end is literal
          tokenBuffer += c;
        }
      }
      else{//outside quotes, backlash escapes
        escaped = true;
      }
    }
     else if (c == '\'' && !insideDoubleQuotes && !escaped)
    {
      insideSingleQuotes = !insideSingleQuotes;
    }
    else if (c == '"' && !insideSingleQuotes && !escaped)
    {
      insideDoubleQuotes = !insideDoubleQuotes;
    }
    else if (c == ' ' && !insideSingleQuotes && !insideDoubleQuotes)
    {
      if (!tokenBuffer.empty())
      {
        outputTokens.push_back(tokenBuffer);
        tokenBuffer = "";
      }
    }
    else
    {
      tokenBuffer += c;
    }
  }
  if (!tokenBuffer.empty())
  {
    outputTokens.push_back(tokenBuffer);
  }
  return outputTokens;
}

bool specialChar(char c){
  return (c == '\\' || c == '$' || c == '"' || c == '\n');
}

bool properExit(const std::string & command, std::vector<std::string> args){
    if (command != "exit") return false;

    int code = 0;
    std::from_chars_result res = std::from_chars(args[0].data(), args[0].data() + args[0].size(), code);
    if (res.ec != std::errc() || res.ptr != args[0].data() + args[0].size()) {
        std::cout << "exit: numeric argument required" << std::endl;
        return false;
    }
    // terminate process with provided status
    std::exit(code);
    return true; // unreachable, but keeps the signature consistent

}

bool isBuiltin(const std::string & command){
	return command == "echo" || command == "pwd" || command == "cd" || command == "exit" || command == "type";
}

bool fileExists(const std::string &path){
  return access(path.c_str(), X_OK) == 0;
}

std::string existsInPath(const std::string &command){

  const char *pathEnv = std::getenv("PATH");
  if (pathEnv == nullptr) return "";

  std::vector<std::string> dirs = splitPaths(std::string(pathEnv));
  for (const std::string &dir : dirs){
    std::string fullPath = dir + "/" + command;
    if (fileExists(fullPath)){
      return fullPath;
    }
  }
  return "";
}

std::string escapeShellArg(const std::string &arg){
  if (arg.find_first_of(" \t\n'\"\\") == std::string::npos){
    return arg;
  }
  if (arg.find('\'') != std::string::npos){
    return "\"" + arg + "\"";
  }
  return "'" + arg + "'";
}
//end of file