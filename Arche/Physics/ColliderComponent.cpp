#include "Arche/Physics/ColliderComponent.h"

#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/GameObject.h"
#include "Arche/Scene/Scene.h"


using namespace arche;

void ColliderComponent::FixedUpdate()
{
    UpdatePos();
    CheckForOverlaps();
}

void ColliderComponent::Render() const
{
	if (m_DrawDebug == false)
		return;

	constexpr SDL_Color color{ 255, 0, 0, 90 };
	const glm::ivec2 position{ m_Pos };
	const glm::ivec2 size{ m_Size };
	Renderer::GetInstance().RenderRect({ position.x, position.y, size.x, size.y }, color);
}

bool ColliderComponent::IsOverlappingWith(const ColliderComponent* other)
{
    //make sure m_Pos is up to date
    UpdatePos();

    const auto otherSize = other->GetSize();
    const auto otherPos = other->GetOwner()->GetTransform()->GetWorldPosition();

    // Check if not overlapping
    if (m_Pos.x > otherPos.x + otherSize.x ||
        m_Pos.x + m_Size.x < otherPos.x ||
        m_Pos.y > otherPos.y + otherSize.y ||
        m_Pos.y + m_Size.y < otherPos.y)
    {
        return false;
    }
    return true;
}

std::pair<ColliderComponent::OverlapData, float> ColliderComponent::IsOverlappingWithDirectional(const ColliderComponent* other)
{
    //make sure m_Pos is up to date
    UpdatePos();

    const auto otherSize = other->GetSize();
    const auto otherPos = other->GetOwner()->GetTransform()->GetWorldPosition();

    // Check if not overlapping
    if (m_Pos.x > otherPos.x + otherSize.x ||
        m_Pos.x + m_Size.x < otherPos.x ||
        m_Pos.y > otherPos.y + otherSize.y ||
        m_Pos.y + m_Size.y < otherPos.y)
    {
        return std::make_pair(OverlapData::Not, 0.f);
    }

    std::vector<std::pair<OverlapData, float>> overlappingSides{};

    // Calculate overlap on each side
    overlappingSides.emplace_back(OverlapData::Left, -1 * (m_Pos.x - otherPos.x - otherSize.x));
    overlappingSides.emplace_back(OverlapData::Right, m_Pos.x + m_Size.x - otherPos.x);
    overlappingSides.emplace_back(OverlapData::Top, -1 * (m_Pos.y - otherPos.y - otherSize.y));
    overlappingSides.emplace_back(OverlapData::Bottom, m_Pos.y + m_Size.y - otherPos.y);

    for (auto& pair : overlappingSides)
    {
        if (pair.second < 0.f)
        {
            pair.second = FLT_MAX;
        }
    }


    std::pair smallestOverlap{ OverlapData::Not, FLT_MAX };


    for (auto& pair : overlappingSides)
    {
        if (pair.second < smallestOverlap.second)
        {
            smallestOverlap = pair;
        }
    }

    return smallestOverlap;

}

void ColliderComponent::SetSize(const glm::vec2& val)
{
     m_Size = val;
}

void ColliderComponent::UpdatePos()
{
    m_Pos = m_pOwner->GetTransform()->GetWorldPosition();
}

void ColliderComponent::SetOverlapFunction(std::function<void(GameObject*)> overlapFunction)
{
    m_OverlapFunction = std::move(overlapFunction);
}

void ColliderComponent::CheckForOverlaps()
{
    // if it has an overlap function
    if (m_OverlapFunction)
    {
        // for all objects in the scene
        for (auto& object : m_pOwner->GetScene()->GetAllObjects())
        {
            // the overlap function can destroy this object or the others, and then they don't count anymore
            if (m_pOwner->IsMarkedAsDead())
                return;
            if (object.get() == m_pOwner || object->IsMarkedAsDead())
                continue;

            //if they have a collider
            ColliderComponent* otherCollComp = object->GetComponent<ColliderComponent>();
            if (otherCollComp)
            {
	            //if they overlap
                if (IsOverlappingWith(otherCollComp))
                {
	                //Call the overlapfunction
                    m_OverlapFunction(otherCollComp->GetOwner());
                }
            }
        }
    }
}