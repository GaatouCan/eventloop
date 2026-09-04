#pragma once

#include "common/common.export.h"
#include "common/AttributeKey.h"

#include <any>
#include <optional>


namespace uranus {

    class COMMON_API AttributeMap {

    public:
        AttributeMap();
        virtual ~AttributeMap();

        template<class T>
        [[nodiscard]] std::optional<T> Attribute(const AttributeKey<T>& key) const;

        template<class T>
        [[nodiscard]] bool HasAttribute(const AttributeKey<T>& key) const;

        template<class T>
        void SetAttribute(const AttributeKey<T>& key, const T &val);

        template<class T>
        void RemoveAttribute(const AttributeKey<T> &key);

    protected:
        [[nodiscard]] virtual std::optional<std::any> FindAttribute(int id) const = 0;
        [[nodiscard]] virtual bool CheckAttribute(int id) const = 0;
        virtual void AssignAttribute(int id, const std::any &val) = 0;
        virtual bool EraseAttribute(int id) = 0;
    };

    template<class T>
    std::optional<T> AttributeMap::Attribute(const AttributeKey<T> &key) const {
        auto ret = this->FindAttribute(key.id_);
        if (!ret.has_value())
            return std::nullopt;

        return std::make_optional(std::any_cast<typename AttributeKey<T>::type>(*ret));
    }

    template<class T>
    void AttributeMap::SetAttribute(const AttributeKey<T> &key, const T &val) {
        this->AssignAttribute(key.id_, std::any(val));
    }

    template<class T>
    bool AttributeMap::HasAttribute(const AttributeKey<T> &key) const {
        return this->CheckAttribute(key.id_);
    }

    template<class T>
    void AttributeMap::RemoveAttribute(const AttributeKey<T> &key) {
        this->EraseAttribute(key.id_);
    }
}
