import { Injectable, NgZone, OnDestroy } from '@angular/core';
import { BehaviorSubject } from 'rxjs';

export interface TradeItem {
  baseId: string;
  count: number;
  name: string;
  category: string;
}

export interface ProximityPromptState {
  visible: boolean;
  targetPlayerId: number;
  targetName: string;
  isDowned: boolean;
}

export interface LocalSpellItem {
  hex: string;
  name: string;
  difficulty: number;
  school: string;
}

export interface DuelState {
  state: number; // 0 none, 1 incoming, 2 active
  partnerId: number;
  partnerName: string;
}

export interface InvasionState {
  active: boolean;
  duration: number;
  title: string;
}

export interface TimeSkipCinematicState {
  active: boolean;
  startHour: number;
  currentHour: number;
  targetHour: number;
  totalHours: number;
}

export interface DownedHudState {
  active: boolean;
  remainingSeconds: number;
  maxSeconds: number;
  givingUp: boolean;
  reviverName: string;
  reviveProgress: number;
}

export interface RevivePromptState {
  visible: boolean;
  targetName: string;
  progressPercent: number;
  isHolding: boolean;
}

export interface CharacterProfile {
  id: string;
  name: string;
  race: string;
  level: number;
  totalPerkPointsEarned: number;
  activePerkProfile: string;
  perkProfiles: Record<string, string[]>;
  preservedModItemsCount: number;
  stashItems?: TradeItem[];
}

export interface HostServerStatus {
  state: number; // 0 error, 1 running, 2 stopped
  message: string;
}

export interface InteractionWheelState {
  visible: boolean;
  targetPlayerId: number;
  targetName: string;
}

export interface TradeState {
  state: number; // 0 closed, 1 incoming, 2 outgoing, 3 active, 4 completed, 5 error
  partnerPlayerId: number;
  partnerName: string;
  statusMessage: string;
  myGold: number;
  partnerGold: number;
  myReady: boolean;
  partnerReady: boolean;
  myConfirmed: boolean;
  partnerConfirmed: boolean;
  myItems: TradeItem[];
  partnerItems: TradeItem[];
}

export interface SpellTeachState {
  active: boolean;
  pendingOffer: boolean;
  action: number; // 0 start, 1 cancelled, 2 completed, 3 error, 4 pending offer
  teacherPlayerId: number;
  teacherName: string;
  spellFormIdHex: string;
  spellName: string;
  difficulty: number; // 1..3
}

export function decodeTradeItems(encoded: string): TradeItem[] {
  if (!encoded) return [];
  return encoded
    .split(';')
    .filter(Boolean)
    .map(chunk => {
      const [baseId, countStr, name, category] = chunk.split('|');
      return {
        baseId: (baseId || '').toUpperCase(),
        count: parseInt(countStr || '1', 10) || 1,
        name: name || `Item ${baseId}`,
        category: category || 'Misc',
      };
    })
    .filter(item => item.baseId.length > 0 && item.count > 0);
}

export function encodeTradeItems(items: TradeItem[]): string {
  return items
    .filter(i => i.baseId && i.count > 0)
    .map(
      i =>
        `${i.baseId}|${i.count}|${i.name.replace(/[|;]/g, ' ')}|${i.category.replace(/[|;]/g, ' ')}`,
    )
    .join(';');
}

const EMPTY_TRADE: TradeState = {
  state: 0,
  partnerPlayerId: 0,
  partnerName: '',
  statusMessage: '',
  myGold: 0,
  partnerGold: 0,
  myReady: false,
  partnerReady: false,
  myConfirmed: false,
  partnerConfirmed: false,
  myItems: [],
  partnerItems: [],
};

@Injectable({ providedIn: 'root' })
export class InteractionService implements OnDestroy {
  public readonly proximity$ = new BehaviorSubject<ProximityPromptState>({
    visible: false,
    targetPlayerId: 0,
    targetName: '',
    isDowned: false,
  });

  public readonly localSpells$ = new BehaviorSubject<LocalSpellItem[]>([]);
  public readonly duel$ = new BehaviorSubject<DuelState>({
    state: 0,
    partnerId: 0,
    partnerName: '',
  });
  public readonly invasion$ = new BehaviorSubject<InvasionState>({
    active: false,
    duration: 0,
    title: '',
  });

  public readonly timeSkip$ = new BehaviorSubject<TimeSkipCinematicState>({
    active: false,
    startHour: 0,
    currentHour: 0,
    targetHour: 0,
    totalHours: 0,
  });

  public readonly downedHud$ = new BehaviorSubject<DownedHudState>({
    active: false,
    remainingSeconds: 45,
    maxSeconds: 45,
    givingUp: false,
    reviverName: '',
    reviveProgress: 0,
  });

  public readonly revivePrompt$ = new BehaviorSubject<RevivePromptState>({
    visible: false,
    targetName: '',
    progressPercent: 0,
    isHolding: false,
  });

  public readonly hostStatus$ = new BehaviorSubject<HostServerStatus>({
    state: 2,
    message: '',
  });

  public readonly wheel$ = new BehaviorSubject<InteractionWheelState>({
    visible: false,
    targetPlayerId: 0,
    targetName: '',
  });

  public readonly trade$ = new BehaviorSubject<TradeState>({ ...EMPTY_TRADE });
  public readonly inventory$ = new BehaviorSubject<TradeItem[]>([]);
  public readonly spellTeach$ = new BehaviorSubject<SpellTeachState>({
    active: false,
    pendingOffer: false,
    action: 1,
    teacherPlayerId: 0,
    teacherName: '',
    spellFormIdHex: '',
    spellName: '',
    difficulty: 1,
  });

  public constructor(private readonly zone: NgZone) {
    skyrimtogether.on(
      'openInteractionWheel',
      this.onOpenWheel.bind(this),
    );
    skyrimtogether.on('setProximityPrompt', this.onSetProximityPrompt.bind(this));
    skyrimtogether.on('setDownedHud', this.onSetDownedHud.bind(this));
    skyrimtogether.on('setRevivePrompt', this.onSetRevivePrompt.bind(this));
    skyrimtogether.on('startTimeSkipCinematic', this.onStartTimeSkip.bind(this));
    skyrimtogether.on('hostServerStatus', this.onHostServerStatus.bind(this));
    skyrimtogether.on('setTradeInventory', this.onSetInventory.bind(this));
    skyrimtogether.on('setLocalSpells', this.onSetLocalSpells.bind(this));
    skyrimtogether.on('setDuelState', this.onSetDuelState.bind(this));
    skyrimtogether.on('setInvasionState', this.onSetInvasionState.bind(this));
    skyrimtogether.on('tradeState', this.onTradeState.bind(this));
    skyrimtogether.on('spellTeachState', this.onSpellTeachState.bind(this));
  }

  public ngOnDestroy(): void {
    skyrimtogether.off('openInteractionWheel');
    skyrimtogether.off('setProximityPrompt');
    skyrimtogether.off('setDownedHud');
    skyrimtogether.off('setRevivePrompt');
    skyrimtogether.off('startTimeSkipCinematic');
    skyrimtogether.off('hostServerStatus');
    skyrimtogether.off('setTradeInventory');
    skyrimtogether.off('setLocalSpells');
    skyrimtogether.off('setDuelState');
    skyrimtogether.off('setInvasionState');
    skyrimtogether.off('tradeState');
    skyrimtogether.off('spellTeachState');
  }

  private onSetProximityPrompt(targetPlayerId: number, targetName: string, isDowned?: number): void {
    this.zone.run(() => {
      this.proximity$.next({
        visible: targetPlayerId > 0,
        targetPlayerId,
        targetName: targetName || 'Player',
        isDowned: !!isDowned,
      });
    });
  }

  private onSetDownedHud(
    active: boolean,
    remainingSeconds: number,
    maxSeconds: number,
    givingUp: boolean,
    reviverName: string,
    reviveProgress: number,
  ): void {
    this.zone.run(() => {
      this.downedHud$.next({
        active: !!active,
        remainingSeconds: remainingSeconds ?? 0,
        maxSeconds: maxSeconds || 45,
        givingUp: !!givingUp,
        reviverName: reviverName || '',
        reviveProgress: reviveProgress || 0,
      });
    });
  }

  private onSetRevivePrompt(
    visible: boolean,
    targetName: string,
    progressPercent: number,
    isHolding: boolean,
  ): void {
    this.zone.run(() => {
      this.revivePrompt$.next({
        visible: !!visible,
        targetName: targetName || 'Ally',
        progressPercent: progressPercent || 0,
        isHolding: !!isHolding,
      });
    });
  }

  private onSetLocalSpells(encoded: string): void {
    this.zone.run(() => {
      const items: LocalSpellItem[] = (encoded || '')
        .split(';')
        .filter(Boolean)
        .map(chunk => {
          const [hex, name, diffStr, school] = chunk.split('|');
          return {
            hex: (hex || '').toUpperCase(),
            name: name || `Spell ${hex}`,
            difficulty: Math.min(3, Math.max(1, parseInt(diffStr || '1', 10) || 1)),
            school: school || 'Other',
          };
        })
        .filter(s => s.hex.length > 0);
      this.localSpells$.next(items);
    });
  }

  private onSetDuelState(payload: string): void {
    this.zone.run(() => {
      const map = new Map<string, string>();
      (payload || '').split(',').forEach(kv => {
        const idx = kv.indexOf('=');
        if (idx > 0) map.set(kv.slice(0, idx), kv.slice(idx + 1));
      });
      this.duel$.next({
        state: parseInt(map.get('state') || '0', 10) || 0,
        partnerId: parseInt(map.get('partner') || '0', 10) || 0,
        partnerName: map.get('name') || '',
      });
    });
  }

  private onSetInvasionState(payload: string): void {
    this.zone.run(() => {
      const map = new Map<string, string>();
      (payload || '').split(',').forEach(kv => {
        const idx = kv.indexOf('=');
        if (idx > 0) map.set(kv.slice(0, idx), kv.slice(idx + 1));
      });
      this.invasion$.next({
        active: map.get('active') === '1',
        duration: parseInt(map.get('duration') || '0', 10) || 0,
        title: map.get('title') || '',
      });
    });
  }

  private timeSkipInterval: any = null;

  private onStartTimeSkip(startHour: number, targetHour: number, totalHours: number): void {
    this.zone.run(() => {
      if (this.timeSkipInterval) {
        clearInterval(this.timeSkipInterval);
      }
      const steps = 25;
      let step = 0;
      this.timeSkip$.next({
        active: true,
        startHour,
        currentHour: startHour,
        targetHour,
        totalHours,
      });
      this.timeSkipInterval = setInterval(() => {
        step += 1;
        const progress = Math.min(1, step / steps);
        const cur = (startHour + totalHours * progress) % 24;
        this.timeSkip$.next({
          active: progress < 1,
          startHour,
          currentHour: cur,
          targetHour,
          totalHours,
        });
        if (progress >= 1) {
          clearInterval(this.timeSkipInterval);
          this.timeSkipInterval = null;
        }
      }, 100);
    });
  }

  private onHostServerStatus(state: number, message: string): void {
    this.zone.run(() => {
      this.hostStatus$.next({ state, message: message || '' });
    });
  }

  private onOpenWheel(targetPlayerId: number, targetName: string): void {
    this.zone.run(() => {
      this.wheel$.next({ visible: true, targetPlayerId, targetName });
    });
  }

  private onSetInventory(encoded: string): void {
    this.zone.run(() => {
      this.inventory$.next(decodeTradeItems(encoded));
    });
  }

  private onTradeState(
    state: number,
    partnerPlayerId: number,
    partnerName: string,
    statusMessage: string,
    myGold: number,
    partnerGold: number,
    myReady: number,
    partnerReady: number,
    myConfirmed: number,
    partnerConfirmed: number,
    myItemsEncoded: string,
    partnerItemsEncoded: string,
  ): void {
    this.zone.run(() => {
      if (state === 3 && this.trade$.value.state !== 3) {
        skyrimtogether.requestLocalInventory();
      }
      this.trade$.next({
        state,
        partnerPlayerId,
        partnerName,
        statusMessage,
        myGold,
        partnerGold,
        myReady: !!myReady,
        partnerReady: !!partnerReady,
        myConfirmed: !!myConfirmed,
        partnerConfirmed: !!partnerConfirmed,
        myItems: decodeTradeItems(myItemsEncoded),
        partnerItems: decodeTradeItems(partnerItemsEncoded),
      });
      if (state === 0 || state === 4) {
        setTimeout(() => {
          if (this.trade$.value.state === state) {
            this.trade$.next({ ...EMPTY_TRADE });
          }
        }, 1800);
      }
    });
  }

  private onSpellTeachState(
    action: number,
    teacherPlayerId: number,
    teacherName: string,
    spellFormIdHex: string,
    spellName: string,
    difficulty: number,
  ): void {
    this.zone.run(() => {
      this.spellTeach$.next({
        active: action === 0,
        pendingOffer: action === 4,
        action,
        teacherPlayerId,
        teacherName,
        spellFormIdHex,
        spellName,
        difficulty: difficulty || 1,
      });
    });
  }

  public closeWheel(): void {
    this.wheel$.next({ visible: false, targetPlayerId: 0, targetName: '' });
    skyrimtogether.closeInteractionWheel();
  }

  public requestTrade(targetPlayerId: number): void {
    this.wheel$.next({ visible: false, targetPlayerId: 0, targetName: '' });
    skyrimtogether.tradeAction(0, targetPlayerId, 0, 0, '');
  }

  public acceptTradeInvite(): void {
    skyrimtogether.tradeAction(1, this.trade$.value.partnerPlayerId, 0, 0, '');
  }

  public declineTradeInvite(): void {
    skyrimtogether.tradeAction(2, this.trade$.value.partnerPlayerId, 0, 0, '');
    this.trade$.next({ ...EMPTY_TRADE });
  }

  public updateOffer(items: TradeItem[], gold: number): void {
    skyrimtogether.tradeAction(
      3,
      this.trade$.value.partnerPlayerId,
      Math.max(0, Math.floor(gold || 0)),
      0,
      encodeTradeItems(items),
    );
  }

  public setReady(ready: boolean): void {
    skyrimtogether.tradeAction(
      4,
      this.trade$.value.partnerPlayerId,
      0,
      ready ? 1 : 0,
      '',
    );
  }

  public confirmTrade(): void {
    skyrimtogether.tradeAction(5, this.trade$.value.partnerPlayerId, 0, 1, '');
  }

  public cancelTrade(): void {
    skyrimtogether.tradeAction(6, this.trade$.value.partnerPlayerId, 0, 0, '');
    this.trade$.next({ ...EMPTY_TRADE });
  }

  public offerSpell(
    targetPlayerId: number,
    spellFormIdHex: string,
    spellName: string,
    difficulty: number,
  ): void {
    this.wheel$.next({ visible: false, targetPlayerId: 0, targetName: '' });
    skyrimtogether.closeInteractionWheel();
    skyrimtogether.spellTeachAction(
      0,
      targetPlayerId,
      spellFormIdHex,
      spellName,
      difficulty,
    );
  }

  public acceptSpellOffer(): void {
    const s = this.spellTeach$.value;
    skyrimtogether.spellTeachAction(
      3,
      s.teacherPlayerId,
      s.spellFormIdHex,
      s.spellName,
      s.difficulty,
    );
    this.spellTeach$.next({ ...s, pendingOffer: false });
  }

  public declineSpellOffer(): void {
    const s = this.spellTeach$.value;
    skyrimtogether.spellTeachAction(
      2,
      s.teacherPlayerId,
      s.spellFormIdHex,
      s.spellName,
      s.difficulty,
    );
    this.spellTeach$.next({ ...s, active: false, pendingOffer: false, action: 1 });
    skyrimtogether.closeInteractionWheel();
  }

  public completeSpellMinigame(): void {
    const s = this.spellTeach$.value;
    skyrimtogether.spellTeachAction(
      1,
      s.teacherPlayerId,
      s.spellFormIdHex,
      s.spellName,
      s.difficulty,
    );
    this.spellTeach$.next({ ...s, active: false, pendingOffer: false, action: 2 });
    setTimeout(() => skyrimtogether.closeInteractionWheel(), 1500);
  }

  public cancelSpellMinigame(): void {
    const s = this.spellTeach$.value;
    skyrimtogether.spellTeachAction(
      2,
      s.teacherPlayerId,
      s.spellFormIdHex,
      s.spellName,
      s.difficulty,
    );
    this.spellTeach$.next({ ...s, active: false, pendingOffer: false, action: 1 });
    skyrimtogether.closeInteractionWheel();
  }
}
