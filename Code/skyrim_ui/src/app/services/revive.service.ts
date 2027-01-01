import { Injectable, OnDestroy } from '@angular/core';
import { BehaviorSubject } from 'rxjs';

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

@Injectable({ providedIn: 'root' })
export class ReviveService implements OnDestroy {
  public readonly downedHud$ = new BehaviorSubject<DownedHudState>({
    active: false,
    remainingSeconds: 0,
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

  private readonly downedHudHandler = this.onDownedHud.bind(this);
  private readonly revivePromptHandler = this.onRevivePrompt.bind(this);

  constructor() {
    skyrimtogether.on('setDownedHud', this.downedHudHandler);
    skyrimtogether.on('setRevivePrompt', this.revivePromptHandler);
  }

  ngOnDestroy(): void {
    skyrimtogether.off('setDownedHud', this.downedHudHandler);
    skyrimtogether.off('setRevivePrompt', this.revivePromptHandler);
  }

  private onDownedHud(
    active: boolean,
    remainingSeconds: number,
    maxSeconds: number,
    givingUp: boolean,
    reviverName: string,
    reviveProgress: number,
  ): void {
    this.downedHud$.next({
      active,
      remainingSeconds: Math.max(0, remainingSeconds || 0),
      maxSeconds: Math.max(1, maxSeconds || 45),
      givingUp: !!givingUp,
      reviverName: reviverName || '',
      reviveProgress: Math.max(0, Math.min(100, reviveProgress || 0)),
    });
  }

  private onRevivePrompt(
    visible: boolean,
    targetName: string,
    progressPercent: number,
    isHolding: boolean,
  ): void {
    this.revivePrompt$.next({
      visible,
      targetName: targetName || '',
      progressPercent: Math.max(0, Math.min(100, progressPercent || 0)),
      isHolding: !!isHolding,
    });
  }
}
