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
  if (input.starts_with("exit")){
    return (input.back());
  }
  std::cout << input << ": command not found" << std::endl;
  }
}
