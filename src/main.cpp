#include <iostream>
#include <string>
#include <unordered_set>

int main() {
  while(true){
    // Flush after every std::cout / std:cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // TODO: Uncomment the code below to pass the first stage
    std::cout << "$ ";

    std::string input;
    std::getline(std::cin,input);

    std::unordered_set<std::string> commands = {"echo","type","exit"}



    if (input.starts_with("exit")){//Exit Command
      return 0;
    }
    else if (input.starts_with("echo")){//Echo Command
      std::cout << input.substr(5) << std::endl;
    }
    else if (input.starts_with("type")){
      if  (input.substr(5) == "exit" || input.substr(5) == "echo" || input.substr(5) == "type"){
        std::cout << input.substr(5) << " is a shell builtin" << std::endl;
      }else{
        std::cout << input.substr(5) << ": not found" << std::endl;
      }
    }
    else{//Command not Found
      std::cout << input << ": command not found" << std::endl;
    }
  }
}
