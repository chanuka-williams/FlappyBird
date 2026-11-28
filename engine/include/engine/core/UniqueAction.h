#pragma once
#include <memory>
#include <type_traits>
#include <utility>

class UniqueAction
{
public:
    UniqueAction() = default;

    template <typename F>
    requires(!std::is_same_v<std::decay_t<F>, UniqueAction> && std::is_invocable_r_v<void, std::decay_t<F>&>)
    explicit UniqueAction(F&& function)
    {
        using Decayed = std::decay_t<F>;

        if constexpr (std::is_pointer_v<Decayed> || std::is_member_pointer_v<Decayed>)
        {
            if (function == nullptr)
                return;
        }

        m_impl = std::make_unique<Model<Decayed>>(std::forward<F>(function));
    }

    UniqueAction(UniqueAction&&) noexcept = default;
    UniqueAction& operator=(UniqueAction&&) noexcept = default;
    UniqueAction(const UniqueAction&) = delete;
    UniqueAction& operator=(const UniqueAction&) = delete;

    void operator()() const
    {
        m_impl->Call();
    }

    explicit operator bool() const noexcept
    {
        return m_impl != nullptr;
    }

private:
    struct Concept
    {
        virtual ~Concept() = default;
        virtual void Call() = 0;
    };

    template <typename F>
    struct Model final : Concept
    {
    public:
        template <typename G>
        requires std::is_constructible_v<F, G&&>
        explicit Model(G&& function) : m_function(std::forward<G>(function))
        {
        }

        void Call() override
        {
            m_function();
        }

    private:
        F m_function;
    };

    std::unique_ptr<Concept> m_impl;
};