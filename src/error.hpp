#pragma once

#include <system_error>
#include <iostream>

namespace DataTransfer
{
    struct Error
    {
        enum class Type {Posix, Timeout, Unknown};

        static Error createTimeout(){
            return {.type = Type::Timeout};
        }

        static Error createError(std::error_code error = {errno, std::generic_category()}){
            return {.type = Type::Posix, .posixCode = error};
        }

        Type type = Type::Unknown;
        std::error_code posixCode = {};
    };

    namespace Helpers
    {
        inline void printError(DataTransfer::Error error)
        {
            switch(error.type)
            {
                case DataTransfer::Error::Type::Posix:
                    std::cout << "Socket error [" << error.posixCode.value() << "]: " << error.posixCode.message() << std::endl;
                    break;
                case DataTransfer::Error::Type::Timeout:
                    std::cout << "Socket timeout error" << std::endl;
                    break;
                case DataTransfer::Error::Type::Unknown:
                    std::cout << "Socket unknown error" << std::endl;
                    break;
            }
        }
    }
}
