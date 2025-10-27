#include <iostream>
#include <string>

int main() {
  while(true){
    // Flush after every std::cout / std:cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // TODO: Uncomment the code below to pass the first stage
    std::cout << "$ ";

    std::string input;
    std::getline(std::cin,input);
    if (input.starts_with("exit")){//Exit Command
      return 0;
    }
    else if (input.starts_with("echo")){//Echo Command
      std::cout << input.substr(5) << std::endl;
    }
    else{//Command not Found
      std::cout << input << ": command not found" << std::endl;
    }
  }
}
