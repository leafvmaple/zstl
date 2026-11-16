// Non-owning intrusive lists. C++20; no allocation or external C runtime.
#pragma once

#include "sys/cstddef.hpp"
#include "sys/type_traits.hpp"
#include "sys/cassert.hpp"

namespace sys {

template<class T, auto MEMBER>
class intrusive_list;

namespace detail {
struct list_link {
    list_link* prev = this;
    list_link* next = this;
};

class list_node_base : private list_link {
    template<class T, auto MEMBER>
    friend class ::sys::intrusive_list;

public:
    list_node_base() noexcept = default;
    list_node_base(const list_node_base&) = delete;
    list_node_base& operator=(const list_node_base&) = delete;
    list_node_base(list_node_base&&) = delete;
    list_node_base& operator=(list_node_base&&) = delete;
    ~list_node_base() { assert(!is_linked()); }

    [[nodiscard]] bool is_linked() const noexcept { return next != this; }
    void unlink() noexcept {
        prev->next = next;
        next->prev = prev;
        prev = next = this;
    }
};
}  // namespace detail

// Must be the first non-static data member of a standard-layout object.
// The object and this node are pointer-interconvertible.
using first_member_list_node = detail::list_node_base;

// Other member nodes borrow their enclosing object, which must outlive them.
template<class T>
class list_node : public detail::list_node_base {
    template<class U, auto MEMBER>
    friend class intrusive_list;
    T* owner_;

public:
    explicit list_node(T& owner) noexcept : owner_(&owner) {}
};

// Objects and their nodes have stable addresses. Insertion borrows; erase only
// detaches. Destruction requires an empty list and never silently unlinks.
// One node can be in one list at a time. An object can have multiple nodes.
template<class T, auto MEMBER>
class intrusive_list {
    static constexpr bool FIRST_MEMBER = is_same_v<decltype(MEMBER), first_member_list_node T::*>;
    static_assert(FIRST_MEMBER || is_same_v<decltype(MEMBER), list_node<T> T::*>);
    static_assert(MEMBER != nullptr);
    detail::list_link head_{};

    static T& value(detail::list_link* node) noexcept {
        if constexpr (FIRST_MEMBER) {
            static_assert(__is_standard_layout(T));
            return *reinterpret_cast<T*>(static_cast<first_member_list_node*>(node));
        } else {
            return *static_cast<list_node<T>*>(node)->owner_;
        }
    }
    static detail::list_link* link(T& object) noexcept { return &(object.*MEMBER); }

    template<bool CONST, bool REVERSE>
    class Iterator {
        friend class intrusive_list;
        template<bool, bool>
        friend class Iterator;
        detail::list_link* current_{};
        const intrusive_list* list_{};
        Iterator(detail::list_link* current, const intrusive_list* list) noexcept : current_(current), list_(list) {}

    public:
        using value_type = T;
        using difference_type = ptrdiff_t;
        using reference = conditional_t<CONST, const T&, T&>;
        using pointer = conditional_t<CONST, const T*, T*>;

        Iterator() noexcept = default;
        template<bool OTHER>
            requires(CONST && !OTHER)
        Iterator(const Iterator<OTHER, REVERSE>& other) noexcept : current_(other.current_), list_(other.list_) {}
        reference operator*() const noexcept {
            assert(list_ && current_ && current_ != &list_->head_);
            return value(current_);
        }
        pointer operator->() const noexcept { return &operator*(); }
        Iterator& operator++() noexcept {
            assert(list_ && current_ && current_ != &list_->head_);
            current_ = REVERSE ? current_->prev : current_->next;
            return *this;
        }
        Iterator operator++(int) noexcept {
            auto old = *this;
            ++*this;
            return old;
        }
        Iterator& operator--() noexcept {
            assert(list_ && current_);
            auto* previous = REVERSE ? current_->next : current_->prev;
            assert(previous != &list_->head_);
            current_ = previous;
            return *this;
        }
        Iterator operator--(int) noexcept {
            auto old = *this;
            --*this;
            return old;
        }
        template<bool OTHER>
        bool operator==(const Iterator<OTHER, REVERSE>& other) const noexcept {
            return current_ == other.current_ && list_ == other.list_;
        }
    };

    template<bool CONST, bool REVERSE>
    struct View {
        using List = conditional_t<CONST, const intrusive_list, intrusive_list>;
        List* list;
        auto begin() const noexcept { return list->template first<CONST, REVERSE>(); }
        auto end() const noexcept { return list->template sentinel<CONST, REVERSE>(); }
    };
    template<bool CONST, bool REVERSE>
    Iterator<CONST, REVERSE> first() const noexcept {
        return {REVERSE ? head_.prev : head_.next, this};
    }
    template<bool CONST, bool REVERSE>
    Iterator<CONST, REVERSE> sentinel() const noexcept {
        return {const_cast<detail::list_link*>(&head_), this};
    }

public:
    using value_type = T;
    using iterator = Iterator<false, false>;
    using const_iterator = Iterator<true, false>;
    using reverse_iterator = Iterator<false, true>;
    using const_reverse_iterator = Iterator<true, true>;

    intrusive_list() noexcept = default;
    intrusive_list(const intrusive_list&) = delete;
    intrusive_list& operator=(const intrusive_list&) = delete;
    intrusive_list(intrusive_list&&) = delete;
    intrusive_list& operator=(intrusive_list&&) = delete;
    ~intrusive_list() { assert(empty()); }

    [[nodiscard]] bool empty() const noexcept { return head_.next == &head_; }
    iterator begin() noexcept { return first<false, false>(); }
    iterator end() noexcept { return sentinel<false, false>(); }
    const_iterator begin() const noexcept { return first<true, false>(); }
    const_iterator end() const noexcept { return sentinel<true, false>(); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }
    reverse_iterator rbegin() noexcept { return first<false, true>(); }
    reverse_iterator rend() noexcept { return sentinel<false, true>(); }
    const_reverse_iterator rbegin() const noexcept { return first<true, true>(); }
    const_reverse_iterator rend() const noexcept { return sentinel<true, true>(); }
    [[nodiscard]] auto reversed() noexcept { return View<false, true>{this}; }
    [[nodiscard]] auto reversed() const noexcept { return View<true, true>{this}; }
    T& front() noexcept { return *begin(); }
    const T& front() const noexcept { return *begin(); }
    T& back() noexcept { return *rbegin(); }
    const T& back() const noexcept { return *rbegin(); }

    // The object must already belong to this list, through MEMBER. Other nodes
    // and other lists do not make iterator_to valid; erasure invalidates it.
    iterator iterator_to(T& object) noexcept {
        assert((object.*MEMBER).is_linked());
        return {link(object), this};
    }
    const_iterator iterator_to(const T& object) const noexcept {
        assert((object.*MEMBER).is_linked());
        return {link(const_cast<T&>(object)), this};
    }
    iterator insert(const_iterator position, T& object) noexcept {
        assert(position.list_ == this && position.current_);
        auto& member = object.*MEMBER;
        assert(!member.is_linked());
        if constexpr (!FIRST_MEMBER) {
            assert(member.owner_ == &object);
        } else {
            assert(static_cast<void*>(&member) == static_cast<void*>(&object));
        }
        detail::list_link* node = &member;
        auto* next = position.current_;
        node->prev = next->prev;
        node->next = next;
        next->prev->next = node;
        next->prev = node;
        return {node, this};
    }
    void push_front(T& object) noexcept { insert(begin(), object); }
    void push_back(T& object) noexcept { insert(end(), object); }
    iterator erase(const_iterator position) noexcept {
        assert(position.list_ == this && position.current_ && position.current_ != &head_);
        auto* next = position.current_->next;
        static_cast<detail::list_node_base*>(position.current_)->unlink();
        return {next, this};
    }
    void clear() noexcept {
        while (!empty())
            erase(begin());
    }

    // Visit each object once, wrapping at the sentinel. The start object must
    // belong to this list. Links must remain unchanged while traversing.
    template<bool CONST>
    class CircularView {
        using List = conditional_t<CONST, const intrusive_list, intrusive_list>;
        using It = Iterator<CONST, false>;
        List* list_;
        It start_;
        struct Cursor {
            List* list;
            It start;
            It current;
            auto& operator*() const noexcept { return *current; }
            Cursor& operator++() noexcept {
                ++current;
                if (current == list->end())
                    current = list->begin();
                if (current == start)
                    current = list->end();
                return *this;
            }
            bool operator==(const Cursor& other) const noexcept { return current == other.current; }
        };

    public:
        CircularView(List& list, It start) noexcept : list_(&list), start_(start) {}
        auto begin() const noexcept { return Cursor{list_, start_, start_}; }
        auto end() const noexcept { return Cursor{list_, start_, list_->end()}; }
    };
    [[nodiscard]] auto circular_from(T* start) noexcept {
        return CircularView<false>{*this, start ? iterator_to(*start) : begin()};
    }
    [[nodiscard]] auto circular_from(const T* start) const noexcept {
        return CircularView<true>{*this, start ? iterator_to(*start) : begin()};
    }
};

}  // namespace sys
