/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

namespace Ui {

class GenericBox;
class DynamicImage;

enum class CollectibleType {
	Phone,
	Username,
};

[[nodiscard]] CollectibleType DetectCollectibleType(const QString &entity);

struct CollectibleInfo {
	QString entity;
	QString copyText;
	std::shared_ptr<DynamicImage> ownerUserpic;
	QString ownerName;
	uint64 cryptoAmount = 0;
	uint64 amount = 0;
	QString cryptoCurrency;
	QString currency;
	QString url;
	TimeId date = 0;
	QString wallet;
	std::optional<std::array<uint32, 4>> backdrop;
};

using UsernameState = rpl::variable<std::shared_ptr<CollectibleInfo>>;

void LiveUsernameBox(
	not_null<Ui::GenericBox*> box,
	std::shared_ptr<UsernameState> state);

void CollectibleInfoBox(not_null<Ui::GenericBox*> box, CollectibleInfo info);

} // namespace Ui
