#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <cstddef>
#include <cstdint>

namespace reflect {

struct AttributeInfo {
    std::string name;
    std::vector<std::string> args;
};

struct FieldInfo {
    std::string name;
    std::string typeName;
    size_t offset = 0;      // 객체 내 바이트 오프셋 (유니온일 경우 0)
    size_t size = 0;        // 바이트 크기
    bool isStatic = false;
    std::vector<AttributeInfo> attributes;

    template <typename T>
    T* GetValuePtr(void* instance) const {
        if (!instance || isStatic) return nullptr;
        return reinterpret_cast<T*>(static_cast<char*>(instance) + offset);
    }

    template <typename T>
    const T* GetValuePtr(const void* instance) const {
        if (!instance || isStatic) return nullptr;
        return reinterpret_cast<const T*>(static_cast<const char*>(instance) + offset);
    }
};

struct ParamInfo {
    std::string name;
    std::string typeName;
};

struct MethodInfo {
    std::string name;
    std::string returnTypeName;
    std::vector<ParamInfo> params;
    bool isStatic = false;
    bool isConst = false;
    bool isVirtual = false;
    std::vector<AttributeInfo> attributes;

    std::function<void(void* instance, void** args, void* ret)> invoker;

    void Invoke(void* instance, void** args = nullptr, void* ret = nullptr) const {
        if (invoker) {
            invoker(instance, args, ret);
        }
    }
};

struct EnumItemInfo {
    std::string name;
    int64_t value = 0;
};

struct BaseClassInfo {
    std::string parentFullName;
    const struct TypeInfo* parentType = nullptr; 
    size_t offset = 0;                           
    bool isVirtual = false;                      
};

enum class TypeKind {
    Class,
    Struct,
    Union,
    Enum,
    Primitive
};

struct TypeInfo {
    std::string name;       // 단축 이름 
    std::string fullName;   // FQN 
    TypeKind kind = TypeKind::Class;
    size_t size = 0;

    std::vector<BaseClassInfo> bases;
    std::vector<const TypeInfo*> derivedTypes;

    std::vector<FieldInfo> fields;
    std::vector<MethodInfo> methods;
    std::vector<EnumItemInfo> enumItems;
    std::vector<AttributeInfo> attributes;

    bool HasAttribute(const std::string& attrName) const {
        for (const auto& attr : attributes) {
            if (attr.name == attrName) return true;
        }
        return false;
    }

    const FieldInfo* FindField(const std::string& fieldName) const {
        for (const auto& field : fields) {
            if (field.name == fieldName) return &field;
        }
        return nullptr;
    }

    const MethodInfo* FindMethod(const std::string& methodName) const {
        for (const auto& method : methods) {
            if (method.name == methodName) return &method;
        }
        return nullptr;
    }
};

class Registry {
public:
    static Registry& Instance() {
        static Registry instance;
        return instance;
    }

    void RegisterType(TypeInfo info);

    void RegisterGlobalField(FieldInfo field);
    void RegisterGlobalMethod(MethodInfo method);

    void ResolveInheritance();

    const TypeInfo* GetTypeByFQN(const std::string& fullName) const;
    std::vector<const TypeInfo*> GetTypesByShortName(const std::string& shortName) const;

    const std::vector<FieldInfo>& GetGlobalFields() const { return globalFields_; }
    const std::vector<MethodInfo>& GetGlobalMethods() const { return globalMethods_; }

private:
    Registry() = default;
    ~Registry() = default;
    Registry(const Registry&) = delete;
    Registry& operator=(const Registry&) = delete;

    std::unordered_map<std::string, TypeInfo> typesByFQN_;
    std::unordered_multimap<std::string, TypeInfo*> typesByShortName_;

    std::vector<FieldInfo> globalFields_;
    std::vector<MethodInfo> globalMethods_;
};

struct AutoRegistrar {
    template <typename Func>
    explicit AutoRegistrar(Func&& registerFunc) {
        registerFunc(Registry::Instance());
    }
};

} // namespace reflect

#define REFLECT_CONCAT_IMPL(a, b) a##b
#define REFLECT_CONCAT(a, b) REFLECT_CONCAT_IMPL(a, b)
#define REFLECT_AUTO_REGISTER(...) \
    namespace { \
        static ::reflect::AutoRegistrar REFLECT_CONCAT(_auto_reg_, __LINE__)(__VA_ARGS__); \
    }
