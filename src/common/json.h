#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <utility>
#include <initializer_list>
#include <tuple>
#include <cstdint>

namespace Json {

enum class Type { Null, Bool, Number, String, Array, Object };

struct Value {
    Type type = Type::Null;
    bool boolVal = false;
    double numVal = 0;
    std::string strVal;
    std::vector<Value> arrVal;
    // Not a plain member: GCC 11 rejects unordered_map<string, Value> inside
    // Value (pair<const string, Value> needs a complete Value). The map
    // definition is deferred to json.cpp, after Value is complete.
    struct Obj;
    Obj* objVal = nullptr;

    Value();
    Value(Value&& other) noexcept;
    Value& operator=(Value&& other) noexcept;
    ~Value();

    const Value& operator[](const char* key) const;
    const Value& operator[](const std::string& key) const;
    const Value& operator[](size_t idx) const;
    bool has(const std::string& key) const;

    // Object map access. obj() is empty for non-objects. set() makes an empty
    // object of a non-object lazily, so always_ok writes never touch fields the
    // caller did not set.
    const std::unordered_map<std::string, Value>& obj() const;
    const Value* find(const std::string& key) const;
    Value& set(const std::string& key);
    Value& set(const char* key) { return set(std::string(key)); }
    void setAll(std::initializer_list<std::tuple<const char*, Value>> kv);

    const std::string& str() const { return strVal; }
    int64_t integer() const { return (int64_t)numVal; }
    double number() const { return numVal; }
    bool boolean() const { return boolVal; }
    size_t size() const;
    bool isNull() const { return type == Type::Null; }
};

Value Parse(const std::string& json);
std::string Stringify(const Value& val);

// Structural equality, independent of object key order. Stringify can't be used
// to compare values because objVal is an unordered_map and serializes in bucket
// order, so two equal objects may produce different strings.
bool DeepEqual(const Value& a, const Value& b);

// builders
Value String(const std::string& s);
Value Number(double n);
Value Array();
Value Object();

} // namespace Json
