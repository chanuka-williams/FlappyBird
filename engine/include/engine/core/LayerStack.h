#pragma once
#include <algorithm>
#include <memory>
#include <vector>

#include "engine/core/Layer.h"
#include "engine/core/UniqueAction.h"

namespace engine::core
{

class LayerStack
{

public:
    LayerStack() = default;
    ~LayerStack()
    {
        m_isShuttingDown = true;
    };

    template <std::derived_from<Layer> LayerToPush, typename... Args>
    void QueuePush(Args&&... args)
    {
        if (m_isShuttingDown)
            throw std::logic_error(
                std::string("Tried to push layer onto layer stack when layer stack being destroyed."));

        auto factory = [this, ... capturedArgs = std::forward<Args>(args)]() mutable {
            m_layers.emplace_back(std::make_unique<LayerToPush>(std::forward<decltype(capturedArgs)>(capturedArgs)...));
        };

        m_queuedActions.emplace_back(std::move(factory));
    }

    template <std::derived_from<Layer> FromLayer, std::derived_from<Layer> ToLayer, typename... Args>
    void QueueTransition(Args&&... args)
    {
        if (m_isShuttingDown)
            throw std::logic_error(std::string("Tried to transition layer when layer stack being destroyed."));

        auto factory = [this, ... capturedArgs = std::forward<Args>(args)]() mutable {
            auto it = FindLayer<FromLayer>();

            if (it == m_layers.end())
                throw std::logic_error(std::string("From layer not found to transition."));

            *it = std::make_unique<ToLayer>(std::forward<Args>(capturedArgs)...);
        };

        m_queuedActions.emplace_back(std::move(factory));
    }

    template <std::derived_from<Layer> Reference, std::derived_from<Layer> LayerToInsert, typename... Args>
    void QueueInsertAbove(Args&&... args)
    {
        if (m_isShuttingDown)
            throw std::logic_error(
                std::string("Tried to insert layer above another layer when layer stack being destroyed."));

        auto factory = [this, ... capturedArgs = std::forward<Args>(args)]() mutable {
            auto layer = std::make_unique<LayerToInsert>(std::move(capturedArgs)...);
            auto it = FindLayer<Reference>();

            if (it == m_layers.end())
                throw std::logic_error(std::string("Reference layer not found to insert a layer above it."));

            m_layers.insert(std::next(it), std::move(layer));
        };

        m_queuedActions.emplace_back(std::move(factory));
    }

    template <std::derived_from<Layer> Reference, std::derived_from<Layer> LayerToInsert, typename... Args>
    void QueueInsertBelow(Args&&... args)
    {
        if (m_isShuttingDown)
            throw std::logic_error(
                std::string("Tried to insert layer below another layer when layer stack being destroyed."));

        auto factory = [this, ... capturedArgs = std::forward<Args>(args)]() mutable {
            auto layer = std::make_unique<LayerToInsert>(std::move(capturedArgs)...);
            auto it = FindLayer<Reference>();

            if (it == m_layers.end())
                throw std::logic_error(std::string("Reference layer not found to insert a layer below it."));

            m_layers.insert(it, std::move(layer));
        };

        m_queuedActions.emplace_back(std::move(factory));
    }

    template <std::derived_from<Layer> LayerToErase>
    void QueueRemove()
    {
        if (m_isShuttingDown)
            throw std::logic_error(std::string("Tried to remove layer when layer stack being destroyed."));

        auto factory = [this]() mutable {
            auto it = FindLayer<LayerToErase>();

            if (it == m_layers.end())
                throw std::logic_error(std::string("Layer not found to erase it."));

            m_layers.erase(it);
        };

        m_queuedActions.emplace_back(std::move(factory));
    }

    void ProcessActions()
    {
        const auto actions = std::move(m_queuedActions);
        m_queuedActions.clear();

        for (auto& action : actions)
            action();
    }

    auto begin()
    {
        return m_layers.begin();
    }

    auto end()
    {
        return m_layers.end();
    }

    [[nodiscard]] auto begin() const
    {
        return m_layers.cbegin();
    }

    [[nodiscard]] auto end() const
    {
        return m_layers.cend();
    }

private:
    template <typename T>
    auto FindLayer()
    {
        return std::ranges::find_if(m_layers,
                                    [](const auto& layer) { return dynamic_cast<T*>(layer.get()) != nullptr; });
    }

private:
    std::vector<std::unique_ptr<Layer>> m_layers{};
    std::vector<UniqueAction> m_queuedActions;
    bool m_isShuttingDown = false;
};

} // namespace engine::core