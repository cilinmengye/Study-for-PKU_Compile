#pragma once

#include <iostream>
#include <string>
#include "koopa.h"

namespace koopaIr {
    class KoopaIrParser {
        private:
            const std::string str_koopaIr;
            koopa_program_t inMem_koopaIr;
            koopa_raw_program_t raw_inMem_koopaIr;
            koopa_raw_program_builder_t raw_builder;

        public:
            KoopaIrParser(const std::string &s) : str_koopaIr(s) { }
            
            ~KoopaIrParser() {
                if (inMem_koopaIr != nullptr) 
                    koopa_delete_program(inMem_koopaIr);
                if (raw_builder != nullptr)
                    koopa_delete_raw_program_builder(raw_builder);
            }

            void koopaIr_parse_strIr2RawIr() {
                // str.c_str() std::string str 转化为 const char *str
                koopa_error_code_t ret = koopa_parse_from_string(str_koopaIr.c_str(), &inMem_koopaIr);
                assert(ret == KOOPA_EC_SUCCESS);  // 确保解析时没有出错
                // 创建一个 raw program builder, 用来构建 raw program
                raw_builder = koopa_new_raw_program_builder();
                // 将 Koopa IR 程序转换为 raw program
                raw_inMem_koopaIr = koopa_build_raw_program(raw_builder, inMem_koopaIr);
            }

            void koopaIr_parse_rawIr2strRiscv(std::string &s) {
                koopaIr_parse_raw(raw_inMem_koopaIr, s);
            }

            // 根节点 program
            void koopaIr_parse_raw(const koopa_raw_program_t &program, std::string &s) {
                s += "\t.text\n";
                koopaIr_parse_raw(program.values, s);   // 解析全部全局变量
                koopaIr_parse_raw(program.funcs, s);    // 解析program全部函数
            }

            // function
            void koopaIr_parse_raw(const koopa_raw_function_t &func, std::string &s) {
                s += "\t.globl "; s += func->name + 1; s += "\n";
                s += func->name + 1; s += ":\n";    // 在IR中name记录的是类似@main这样的写法，我们要跳过@ 
                koopaIr_parse_raw(func->bbs, s);   // 解析function全部basic block
            }

            // basic block
            void koopaIr_parse_raw(const koopa_raw_basic_block_t &bb, std::string &s) {
                koopaIr_parse_raw(bb->insts, s);   // 解析basic block全部instruction
            }

            // instruction
            void koopaIr_parse_raw(const koopa_raw_value_t &value, std::string &s) {
                switch(value->kind.tag) {
                    case KOOPA_RVT_RETURN:
                        koopaIr_parse_raw(value->kind.data.ret, s);
                        s += "\tret\n";
                        break;
                    default: assert(0);
                }
            }

            // 各个子节点的抽象 raw slice
            void koopaIr_parse_raw(const koopa_raw_slice_t &slice, std::string &s) {
                for (size_t i = 0; i < slice.len; i++) {    // 遍历raw slice中全部的内容
                    auto ptr = slice.buffer[i]; // 获得到raw slice item之一
                    // raw slice的类型有Unknown. Type. Function. Basic block. Value.
                    switch(slice.kind) {
                        case KOOPA_RSIK_FUNCTION:
                            koopaIr_parse_raw(reinterpret_cast<koopa_raw_function_t>(ptr), s);
                            break;
                        case KOOPA_RSIK_BASIC_BLOCK:
                            koopaIr_parse_raw(reinterpret_cast<koopa_raw_basic_block_t>(ptr), s);
                            break;
                        case KOOPA_RSIK_VALUE:
                            koopaIr_parse_raw(reinterpret_cast<koopa_raw_value_t>(ptr), s);
                            break;
                        default: assert(0);
                        // case KOOPA_RSIK_UNKNOWN
                        // case KOOPA_RSIK_TYPE
                    }
                }
            }

            // ret 指令
            void koopaIr_parse_raw(const koopa_raw_return_t &ret, std::string &s) {
                koopa_raw_value_t ret_value = ret.value;
                switch(ret_value->kind.tag) {
                    case KOOPA_RVT_INTEGER: {
                        int32_t val = ret_value->kind.data.integer.value;
                        s += "\tli a0, " + std::to_string(val) + "\n";
                        break;
                    }
                    default: assert(0);
                }
            }

    };
}