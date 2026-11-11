#pragma once

#include "common.export.h"
#include "AttributeKey.h"

#include <any>
#include <optional>


namespace uranus::common {

    class COMMON_API AttributeMap {

    public:
        AttributeMap();
        virtual ~AttributeMap();

        template<class T>
        [[nodiscard]] std::optional<T> attr(const AttributeKey<T>& key) const;

        template<class T>
        [[nodiscard]] bool hasAttr(const AttributeKey<T>& key) const;

        template<class T>
        void setAttr(const AttributeKey<T>& key, const T &val);

        template<class T>
        void removeAttr(const AttributeKey<T> &key);

    protected:
        [[nodiscard]] virtual std::optional<std::any> findAttr(int id) const = 0;
        [[nodiscard]] virtual bool checkAttr(int id) const = 0;
        virtual void assignAttr(int id, const std::any &val) = 0;
        virtual bool eraseAttr(int id) = 0;
    };

    template<class T>
    std::optional<T> AttributeMap::attr(const AttributeKey<T> &key) const {
        auto ret = this->findAttr(key.id_);
        if (!ret.has_value())
            return std::nullopt;

        return std::make_optional(std::any_cast<typename AttributeKey<T>::type>(*ret));
    }

    template<class T>
    void AttributeMap::setAttr(const AttributeKey<T> &key, const T &val) {
        this->assignAttr(key.id_, std::any(val));
    }

    template<class T>
    bool AttributeMap::hasAttr(const AttributeKey<T> &key) const {
        return this->checkAttr(key.id_);
    }

    template<class T>
    void AttributeMap::removeAttr(const AttributeKey<T> &key) {
        this->eraseAttr(key.id_);
    }
}
