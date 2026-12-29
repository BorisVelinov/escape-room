#include "UI/HUDWidget.h"

#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/SaveSubsystem.h"
#include "Interaction/InteractionComponent.h"
#include "Engine/Texture2D.h"
#include "Input/Events.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Player/HeldItemComponent.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Толкова квадратчета се събират в лентата. Останалите са в инвентара. */
	constexpr int32 BarSlots = 9;
	/** Колко секунди стои съобщението за запис. */
	constexpr double SaveNotice = 4.0;
}

void UItemSlotWidget::Setup(const UItemDefinition* InItem, bool bInSelected)
{
	Item = InItem;
	bSelected = bInSelected;
	LabelText->SetText(InItem->Label);
	Icon->SetBrushFromTexture(InItem->Icon);
	Icon->SetVisibility(InItem->Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	UpdateFrame(false);
}

void UItemSlotWidget::UpdateFrame(bool bHovered)
{
	Frame->SetBrushColor(bSelected ? FLinearColor(0.80f, 0.50f, 0.13f, 1.f) : bHovered ? FLinearColor(0.32f, 0.33f, 0.31f, 1.f) : FLinearColor(0.075f, 0.08f, 0.078f, 0.9f));
}

FReply UItemSlotWidget::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && OnClicked.IsBound())
	{
		// Натискането може да пресъздаде квадратчетата, затова делегатът се копира.
		const FItemSlotClicked Clicked = OnClicked;
		Clicked.Execute();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(Geometry, MouseEvent);
}

void UItemSlotWidget::NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	Super::NativeOnMouseEnter(Geometry, MouseEvent);
	UpdateFrame(true);
}

void UItemSlotWidget::NativeOnMouseLeave(const FPointerEvent& MouseEvent)
{
	Super::NativeOnMouseLeave(MouseEvent);
	UpdateFrame(false);
}

void UHUDWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);

	ANereyCharacter* Current = GetOwningPlayerPawn<ANereyCharacter>();
	if (!Current)
	{
		return;
	}
	if (Player != Current)
	{
		BindPlayer(Current);
	}

	const FText& Prompt = Current->GetInteraction()->GetPrompt();
	// Докато героят чете часовника, надписът би закрил точно текста му. E пак действа.
	PromptText->SetText(Prompt.IsEmpty() || Current->GetWatch()->GetRaise() > 0.5f ? FText::GetEmpty() : FText::Format(LOCTEXT("Prompt", "[E]  {0}"), Prompt));
	HintText->SetText(Current->GetHint());
	// Бележката към предмет не е реч: вижда се и без субтитри, но чака капитанът да свърши.
	SubtitleText->SetText(Current->GetShownSubtitle());
	const double SinceSave = GetWorld()->GetSubsystem<USaveSubsystem>()->GetSecondsSinceSave();
	SaveText->SetRenderOpacity(static_cast<float>(FMath::Clamp(SaveNotice - SinceSave, 0.0, 1.0)));
	Crosshair->SetVisibility(Current->IsAwake() && !Current->IsCinematic() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	Crosshair->SetRenderScale(FVector2D(Prompt.IsEmpty() ? 1.0 : 2.0));

	// Отблизо предметът е на целия екран: нищо не бива да закрива буквите по него.
	const float Clear = Current->IsCinematic() ? 0.f : 1.f - Current->GetHeldItem()->GetClose();
	for (UWidget* Part : TArray<UWidget*>{ ItemsBox, SelectedText, Crosshair })
	{
		Part->SetRenderOpacity(Clear);
	}

	const FVector2D Eyelid(1.0, 1.0 - Current->GetEyeOpenness());
	UpperEyelid->SetRenderScale(Eyelid);
	LowerEyelid->SetRenderScale(Eyelid);
}

void UHUDWidget::BindPlayer(ANereyCharacter* NewPlayer)
{
	Player = NewPlayer;
	NewPlayer->GetInventory()->OnChanged.AddUObject(this, &UHUDWidget::RefreshItems);
	RefreshItems();
}

void UHUDWidget::RefreshItems()
{
	ItemsBox->ClearChildren();
	if (!Player.IsValid() || !ItemSlotClass)
	{
		return;
	}
	const UInventoryComponent* Inventory = Player->GetInventory();
	const int32 Count = Inventory->GetItems().Num();
	const int32 First = FMath::Clamp(Inventory->GetSelectedIndex() - BarSlots / 2, 0, FMath::Max(0, Count - BarSlots));
	for (int32 Index = First; Index < FMath::Min(Count, First + BarSlots); ++Index)
	{
		UItemSlotWidget* Entry = CreateWidget<UItemSlotWidget>(this, ItemSlotClass);
		Entry->Setup(Inventory->GetItems()[Index], Index == Inventory->GetSelectedIndex());
		ItemsBox->AddChildToHorizontalBox(Entry)->SetPadding(FMargin(4.f, 0.f));
	}
	const UItemDefinition* Selected = Inventory->GetSelected();
	SelectedText->SetText(Selected ? Selected->DisplayName : FText::GetEmpty());
}

#undef LOCTEXT_NAMESPACE
