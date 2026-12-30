//
// Copyright (C) 2004-2007 Maciej Sobczak, Stephen Hutton
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// https://www.boost.org/LICENSE_1_0.txt)
//

#include "soci/oracle/soci-oracle.h"
#include "clob.h"
#include "soci/soci-platform.h"
#include "soci-vector-helpers.h"
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>

using namespace soci;
using namespace soci::details;
using namespace soci::details::oracle;

void oracle_vector_use_type_backend::prepare_indicators(std::size_t size)
{
    if (size == 0)
    {
         throw soci_error("Vectors of size 0 are not allowed.");
    }

    indOCIHolderVec_.resize(size);
}

void oracle_vector_use_type_backend::prepare_for_bind(
    void * & data, sb4 & elementSize, ub2 & oracleType)
{
    switch (type_)
    {
    // simple cases
    case x_char:
        {
            oracleType = SQLT_AFC;
            elementSize = sizeof(char);
            std::vector<char> *vp = static_cast<std::vector<char> *>(data_);
            std::vector<char> &v(*vp);
            prepare_indicators(size());
            data = &v[begin_];
        }
        break;
    case x_int8:
        {
            oracleType = SQLT_INT;
            elementSize = sizeof(int8_t);
            std::vector<int8_t> *vp = static_cast<std::vector<int8_t> *>(data_);
            std::vector<int8_t> &v(*vp);
            prepare_indicators(size());
            data = &v[begin_];
        }
        break;
    case x_uint8:
        {
            oracleType = SQLT_UIN;
            elementSize = sizeof(uint8_t);
            std::vector<uint8_t> *vp = static_cast<std::vector<uint8_t> *>(data_);
            std::vector<uint8_t> &v(*vp);
            prepare_indicators(size());
            data = &v[begin_];
        }
        break;
    case x_int16:
        {
            oracleType = SQLT_INT;
            elementSize = sizeof(int16_t);
            std::vector<int16_t> *vp = static_cast<std::vector<int16_t> *>(data_);
            std::vector<int16_t> &v(*vp);
            prepare_indicators(size());
            data = &v[begin_];
        }
        break;
    case x_uint16:
        {
            oracleType = SQLT_UIN;
            elementSize = sizeof(uint16_t);
            std::vector<uint16_t> *vp = static_cast<std::vector<uint16_t> *>(data_);
            std::vector<uint16_t> &v(*vp);
            prepare_indicators(size());
            data = &v[begin_];
        }
        break;
    case x_int32:
        {
            oracleType = SQLT_INT;
            elementSize = sizeof(int32_t);
            std::vector<int32_t> *vp = static_cast<std::vector<int32_t> *>(data_);
            std::vector<int32_t> &v(*vp);
            prepare_indicators(size());
            data = &v[begin_];
        }
        break;
    case x_uint32:
        {
            oracleType = SQLT_UIN;
            elementSize = sizeof(uint32_t);
            std::vector<uint32_t> *vp = static_cast<std::vector<uint32_t> *>(data_);
            std::vector<uint32_t> &v(*vp);
            prepare_indicators(size());
            data = &v[begin_];
        }
        break;
    case x_double:
        {
            oracleType = statement_.session_.get_double_sql_type();
            elementSize = sizeof(double);
            std::vector<double> *vp = static_cast<std::vector<double> *>(data_);
            std::vector<double> &v(*vp);
            prepare_indicators(size());
            data = &v[begin_];
        }
        break;

    // cases that require adjustments and buffer management

    case x_int64:
        {
            std::size_t const vecSize = size();
            std::size_t const entrySize = 100; // arbitrary
            std::size_t const bufSize = entrySize * vecSize;
            buf_ = new char[bufSize];

            oracleType = SQLT_STR;
            data = buf_;
            elementSize = entrySize;

            prepare_indicators(vecSize);
        }
        break;
    case x_uint64:
        {
            std::size_t const vecSize = size();
            std::size_t const entrySize = 100; // arbitrary
            std::size_t const bufSize = entrySize * vecSize;
            buf_ = new char[bufSize];

            oracleType = SQLT_STR;
            data = buf_;
            elementSize = entrySize;

            prepare_indicators(vecSize);
        }
        break;
    case x_stdstring:
        {
            std::vector<std::string> *vp
                = static_cast<std::vector<std::string> *>(data_);
            std::vector<std::string> &v(*vp);

            std::size_t maxSize = 0;
            std::size_t const vecSize = size();
            prepare_indicators(vecSize);

            // Forget the sizes used by the previous execution, if any.
            sizes_.clear();

            for (std::size_t i = 0; i != vecSize; ++i)
            {
                std::size_t sz = v[begin_ + i].length();
                sizes_.push_back(static_cast<ub2>(sz));
                maxSize = sz > maxSize ? sz : maxSize;
            }

            buf_ = new char[maxSize * vecSize];
            char *pos = buf_;
            for (std::size_t i = 0; i != vecSize; ++i)
            {
                strncpy(pos, v[begin_ + i].c_str(), v[begin_ + i].length());
                pos += maxSize;
            }

            oracleType = SQLT_CHR;
            data = buf_;
            elementSize = static_cast<sb4>(maxSize);
        }
        break;
    case x_stdtm:
        {
            std::size_t const vecSize = size();
            prepare_indicators(vecSize);

            sb4 const dlen = 7; // size of SQLT_DAT
            buf_ = new char[dlen * vecSize];

            oracleType = SQLT_DAT;
            data = buf_;
            elementSize = dlen;
        }
        break;

    case x_xmltype:
    case x_longstring:
        {
            std::size_t const vecSize = size();
            prepare_indicators(vecSize);

            // All locators are initially null, so that free_buffer() can be
            // used even if creating some of the LOBs fails.
            sb4 const dlen = sizeof(OCILobLocator*);
            buf_ = new char[dlen * vecSize]();
            lobCount_ = vecSize;

            oracleType = SQLT_CLOB;
            data = buf_;
            elementSize = dlen;
        }
        break;

    case x_statement:
    case x_rowid:
    case x_blob:
    case x_stdwstring:
        throw soci_error("Unsupported type for vector use parameter");
    }
}

void oracle_vector_use_type_backend::bind_by_pos_bulk(int & position,
    void * data, exchange_type type,
    std::size_t begin, std::size_t * end)
{
    data_ = data; // for future reference
    type_ = type; // for future reference
    begin_ = begin;
    end_ = end;

    end_var_ = full_size();

    bind_position_ = position++;
}

void oracle_vector_use_type_backend::bind_by_name_bulk(
    std::string const &name, void *data, exchange_type type,
    std::size_t begin, std::size_t * end)
{
    data_ = data; // for future reference
    type_ = type; // for future reference
    begin_ = begin;
    end_ = end;

    end_var_ = full_size();

    bind_name_ = name;
}

void oracle_vector_use_type_backend::pre_use(indicator const *ind)
{
    ub2 oracleType SOCI_DUMMY_INIT(0);
    sb4 elementSize SOCI_DUMMY_INIT(0);
    void * dataBuf SOCI_DUMMY_INIT(nullptr);

    // The buffer is allocated again below, so free the one used by the
    // previous execution of the statement, if any.
    free_buffer();

    prepare_for_bind(dataBuf, elementSize, oracleType);

    ub2 *sizesP = nullptr; // used only for std::string
    if (type_ == x_stdstring)
    {
        sizesP = &sizes_[0];
    }

    // first deal with data
    if (type_ == x_stdstring)
    {
        // nothing to do - already done in prepare_for_bind()
    }
    else if (type_ == x_int64)
    {
        std::vector<int64_t> *vp
            = static_cast<std::vector<int64_t> *>(data_);
        std::vector<int64_t> &v(*vp);

        char *pos = buf_;
        std::size_t const entrySize = 100; // arbitrary, but consistent
        std::size_t const vecSize = size();
        for (std::size_t i = 0; i != vecSize; ++i)
        {
            snprintf(pos, entrySize, "%" LL_FMT_FLAGS "d",
                static_cast<long long>(v[begin_ + i]));
            pos += entrySize;
        }
    }
    else if (type_ == x_uint64)
    {
        std::vector<uint64_t> *vp
            = static_cast<std::vector<uint64_t> *>(data_);
        std::vector<uint64_t> &v(*vp);

        char *pos = buf_;
        std::size_t const entrySize = 100; // arbitrary, but consistent
        std::size_t const vecSize = size();
        for (std::size_t i = 0; i != vecSize; ++i)
        {
            snprintf(pos, entrySize, "%" LL_FMT_FLAGS "u",
                static_cast<unsigned long long>(v[begin_ + i]));
            pos += entrySize;
        }
    }
    else if (type_ == x_stdtm)
    {
        std::vector<std::tm> *vp
            = static_cast<std::vector<std::tm> *>(data_);
        std::vector<std::tm> &v(*vp);

        ub1* pos = reinterpret_cast<ub1*>(buf_);
        std::size_t const vecSize = size();
        for (std::size_t i = 0; i != vecSize; ++i)
        {
            std::tm & t = v[begin_ + i];

            *pos++ = static_cast<ub1>(100 + (1900 + t.tm_year) / 100);
            *pos++ = static_cast<ub1>(100 + t.tm_year % 100);
            *pos++ = static_cast<ub1>(t.tm_mon + 1);
            *pos++ = static_cast<ub1>(t.tm_mday);
            *pos++ = static_cast<ub1>(t.tm_hour + 1);
            *pos++ = static_cast<ub1>(t.tm_min + 1);
            *pos++ = static_cast<ub1>(t.tm_sec + 1);
        }
    }
    else if (type_ == x_longstring || type_ == x_xmltype)
    {
        OCILobLocator** const lobps = reinterpret_cast<OCILobLocator**>(buf_);

        std::size_t const vecSize = size();
        for (std::size_t i = 0; i != vecSize; ++i)
        {
            if (!ind || ind[begin_ + i] != i_null)
            {
                lobps[i] = create_temp_lob(statement_.session_);
                write_to_lob(statement_.session_, lobps[i],
                    vector_string_value(type_, data_, begin_ + i));
            }
        }
    }

    // then handle indicators
    if (ind != nullptr)
    {
        std::size_t const vecSize = size();
        for (std::size_t i = 0; i != vecSize; ++i)
        {
            if (ind[begin_ + i] == i_null)
            {
                indOCIHolderVec_[i] = -1; // null
            }
            else
            {
                indOCIHolderVec_[i] = 0;  // value is OK
            }
        }
    }
    else
    {
        // no indicators - treat all fields as OK
        std::size_t const vecSize = size();
        for (std::size_t i = 0; i != vecSize; ++i)
        {
            indOCIHolderVec_[i] = 0;  // value is OK
        }
    }

    sword res;
    if (bind_name_.empty())
    {
        res = OCIBindByPos(statement_.stmtp_, &bindp_,
            statement_.session_.errhp_,
            bind_position_, dataBuf, elementSize, oracleType,
            &indOCIHolderVec_[0], sizesP, nullptr, 0, nullptr, OCI_DEFAULT);
    }
    else
    {
        res = OCIBindByName(statement_.stmtp_, &bindp_,
            statement_.session_.errhp_,
            reinterpret_cast<text*>(const_cast<char*>(bind_name_.c_str())),
            static_cast<sb4>(bind_name_.size()),
            dataBuf, elementSize, oracleType,
            &indOCIHolderVec_[0], sizesP, nullptr, 0, nullptr, OCI_DEFAULT);
    }

    if (res != OCI_SUCCESS)
    {
        throw oracle_soci_error(res, statement_.session_.errhp_);
    }
}

std::size_t oracle_vector_use_type_backend::size() const
{
    // as a special error-detection measure, check if the actual vector size
    // was changed since the original bind (when it was stored in end_var_):
    const std::size_t actual_size = full_size();
    if (actual_size != end_var_)
    {
        // ... and in that case return the actual size
        return actual_size;
    }

    if (end_ != nullptr && *end_ != 0)
    {
        return *end_ - begin_;
    }
    else
    {
        return end_var_;
    }
}

std::size_t oracle_vector_use_type_backend::full_size() const
{
    return get_vector_size(type_, data_);
}

void oracle_vector_use_type_backend::free_buffer()
{
    // Don't use size() here, the vector could have been resized since the LOBs
    // were created.
    OCILobLocator** const lobps = reinterpret_cast<OCILobLocator**>(buf_);
    for (std::size_t i = 0; i != lobCount_; ++i)
    {
        if (lobps[i] != nullptr)
        {
            free_lob(statement_.session_, lobps[i]);
        }
    }
    lobCount_ = 0;

    if (buf_ != nullptr)
    {
        delete [] buf_;
        buf_ = nullptr;
    }
}

void oracle_vector_use_type_backend::clean_up()
{
    free_buffer();

    if (bindp_ != nullptr)
    {
        OCIHandleFree(bindp_, OCI_HTYPE_DEFINE);
        bindp_ = nullptr;
    }
}
