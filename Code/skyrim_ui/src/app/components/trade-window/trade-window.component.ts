import { ChangeDetectionStrategy, Component } from '@angular/core';
import {
  InteractionService,
  TradeItem,
  TradeState,
} from 'src/app/services/interaction.service';

@Component({
  selector: 'app-trade-window',
  templateUrl: './trade-window.component.html',
  styleUrls: ['./trade-window.component.scss'],
  changeDetection: ChangeDetectionStrategy.OnPush,
  standalone: false,
})
export class TradeWindowComponent {
  trade$ = this.interaction.trade$.asObservable();
  inventory$ = this.interaction.inventory$.asObservable();

  search = '';
  categoryFilter = 'All';
  readonly categories = [
    'All',
    'Weapon',
    'Armor',
    'Potion',
    'Ingredient',
    'Scroll',
    'Book',
    'Ammo',
    'Misc',
  ];

  localGold = 0;

  constructor(private readonly interaction: InteractionService) {}

  public filteredInventory(items: TradeItem[]): TradeItem[] {
    const q = this.search.trim().toLowerCase();
    return items.filter(item => {
      if (item.category === 'Gold') return false;
      if (this.categoryFilter !== 'All' && item.category !== this.categoryFilter)
        return false;
      if (q && !item.name.toLowerCase().includes(q) && !item.baseId.toLowerCase().includes(q))
        return false;
      return true;
    });
  }

  public addItem(state: TradeState, item: TradeItem): void {
    const next = state.myItems.map(i => ({ ...i }));
    const existing = next.find(i => i.baseId === item.baseId);
    if (existing) {
      if (existing.count < item.count) existing.count += 1;
    } else if (next.length < 12) {
      next.push({ ...item, count: 1 });
    }
    this.interaction.updateOffer(next, this.localGold);
  }

  public removeItem(state: TradeState, baseId: string): void {
    const next = state.myItems
      .map(i => (i.baseId === baseId ? { ...i, count: i.count - 1 } : { ...i }))
      .filter(i => i.count > 0);
    this.interaction.updateOffer(next, this.localGold);
  }

  public onGoldChange(state: TradeState): void {
    this.interaction.updateOffer(state.myItems, this.localGold);
  }

  public toggleReady(state: TradeState): void {
    this.interaction.setReady(!state.myReady);
  }

  public confirm(): void {
    this.interaction.confirmTrade();
  }

  public cancel(): void {
    this.interaction.cancelTrade();
  }

  public accept(): void {
    this.interaction.acceptTradeInvite();
  }

  public decline(): void {
    this.interaction.declineTradeInvite();
  }
}
