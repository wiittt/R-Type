/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** CharacterSelect
*/

#include "client/CharacterSelect.hpp"

CharacterSelect::CharacterSelect()
{
    // for now the same sprite four times with a different color
    _skins = {{
        {"Red Knight", sf::Color(255, 140, 140)},
        {"Blue Knight", sf::Color(140, 180, 255)},
        {"Green Knight", sf::Color(140, 255, 140)},
        {"Gold Knight", sf::Color(255, 230, 120)},
    }};
}

void CharacterSelect::handleKey(sf::Keyboard::Key key)
{
    if (_confirmed)
        return;
    if (key == sf::Keyboard::Key::Left && _selected > 0)
        _selected--;
    if (key == sf::Keyboard::Key::Right && _selected + 1 < SKIN_COUNT)
        _selected++;
    if (key == sf::Keyboard::Key::Enter)
        _confirmed = true;
}

bool CharacterSelect::isConfirmed() const
{
    return _confirmed;
}

std::size_t CharacterSelect::getSelected() const
{
    return _selected;
}

void CharacterSelect::draw(sf::RenderWindow &window, const Hud &hud, SpriteRenderer &sprites) const
{
    // size of the HUD view, not of the window in pixels
    sf::Vector2f size = window.getView().getSize();
    float totalWidth = SKIN_COUNT * SELECT_CARD_WIDTH + (SKIN_COUNT - 1) * SELECT_CARD_GAP;
    float startX = (size.x - totalWidth) / 2.f;

    hud.drawCenteredText(window, "Choose your character", 48, sf::Color::White, {size.x / 2.f, SELECT_TITLE_Y});

    for (std::size_t i = 0; i < SKIN_COUNT; i++) {
        float left = startX + i * (SELECT_CARD_WIDTH + SELECT_CARD_GAP);
        float centerX = left + SELECT_CARD_WIDTH / 2.f;
        sf::Color frame = sf::Color(120, 120, 120);
        float thickness = 2.f;

        // the selected card is framed in yellow
        if (i == _selected) {
            frame = sf::Color::Yellow;
            thickness = 4.f;
        }
        sf::RectangleShape card({SELECT_CARD_WIDTH, SELECT_CARD_HEIGHT});
        card.setPosition({left, SELECT_CARD_TOP});
        card.setFillColor(sf::Color(0, 0, 0, 150));
        card.setOutlineColor(frame);
        card.setOutlineThickness(thickness);
        window.draw(card);

        // the character standing in the card, like a player in the game
        EntityInfo preview;
        preview.id = 0;
        preview.type = EntityType::PLAYER;
        preview.slot = 0;
        preview.state = EntityState::IDLE;
        preview.facingLeft = 0;
        preview.x = centerX - PREVIEW_WIDTH / 2.f;
        preview.y = SELECT_CARD_TOP + 40.f;
        preview.width = static_cast<uint16_t>(PREVIEW_WIDTH);
        preview.height = static_cast<uint16_t>(PREVIEW_HEIGHT);

        // without sprites a rectangle of the color of the character
        if (!sprites.drawPlayer(window, preview, _skins[i].color)) {
            sf::RectangleShape body({PREVIEW_WIDTH, PREVIEW_HEIGHT});
            body.setPosition({preview.x, preview.y});
            body.setFillColor(_skins[i].color);
            window.draw(body);
        }

        hud.drawCenteredText(window, _skins[i].name, 24, frame,
            {centerX, SELECT_CARD_TOP + SELECT_CARD_HEIGHT - 40.f});
    }

    hud.drawCenteredText(window, "Left/Right: choose   Enter: confirm   P: settings", 20,
        sf::Color(180, 180, 180), {size.x / 2.f, size.y - 60.f});
}