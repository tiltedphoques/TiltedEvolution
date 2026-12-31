import {
  ChangeDetectionStrategy,
  ChangeDetectorRef,
  Component,
  HostListener,
  OnDestroy,
  OnInit,
} from '@angular/core';
import { Subscription } from 'rxjs';
import {
  InteractionService,
  SpellTeachState,
} from 'src/app/services/interaction.service';

interface RuneNode {
  index: number;
  x: number;
  y: number;
  symbol: string;
  attuned: boolean;
}

@Component({
  selector: 'app-arcane-resonance',
  templateUrl: './arcane-resonance.component.html',
  styleUrls: ['./arcane-resonance.component.scss'],
  changeDetection: ChangeDetectionStrategy.OnPush,
  standalone: false,
})
export class ArcaneResonanceComponent implements OnInit, OnDestroy {
  state: SpellTeachState | null = null;
  nodes: RuneNode[] = [];
  currentIndex = 0;
  ringScale = 2.0; // shrinks from 2.0 -> 0.5; sweet spot is 0.85..1.25
  status: 'idle' | 'playing' | 'fizzle' | 'success' = 'idle';

  private sub?: Subscription;
  private rafId?: number;
  private lastTime = 0;
  private readonly symbols = ['ᚠ', 'ᚢ', 'ᚦ', 'ᚨ', 'ᚱ'];

  constructor(
    private readonly interaction: InteractionService,
    private readonly cdr: ChangeDetectorRef,
  ) {}

  ngOnInit(): void {
    this.sub = this.interaction.spellTeach$.subscribe(s => {
      this.state = s;
      if (s.active) {
        this.startMinigame(s.difficulty);
      } else {
        this.stopLoop();
        if (s.action === 2) {
          this.status = 'success';
          setTimeout(() => {
            if (this.status === 'success') {
              this.status = 'idle';
              this.cdr.markForCheck();
            }
          }, 1500);
        }
      }
      this.cdr.markForCheck();
    });
  }

  ngOnDestroy(): void {
    this.stopLoop();
    this.sub?.unsubscribe();
  }

  @HostListener('window:keydown', ['$event'])
  onKeyDown(ev: KeyboardEvent): void {
    if (ev.code === 'Space' && this.state?.active && this.status === 'playing') {
      ev.preventDefault();
      this.attemptPulse();
    }
  }

  private startMinigame(difficulty: number): void {
    const count = difficulty >= 3 ? 5 : difficulty === 2 ? 4 : 3;
    const radius = 92;
    this.nodes = Array.from({ length: count }, (_, i) => {
      const angle = (Math.PI * 2 * i) / count - Math.PI / 2;
      return {
        index: i,
        x: Math.cos(angle) * radius,
        y: Math.sin(angle) * radius,
        symbol: this.symbols[i % this.symbols.length],
        attuned: false,
      };
    });
    this.currentIndex = 0;
    this.ringScale = 2.0;
    this.status = 'playing';
    this.lastTime = performance.now();
    this.stopLoop();
    this.rafId = requestAnimationFrame(this.tick);
  }

  private tick = (now: number): void => {
    if (!this.state?.active || this.status !== 'playing') return;
    const dt = (now - this.lastTime) / 1000;
    this.lastTime = now;

    const speed = 0.72 + (this.state.difficulty - 1) * 0.22;
    this.ringScale -= dt * speed;
    if (this.ringScale <= 0.55) {
      this.triggerFizzle();
      return;
    }
    this.cdr.markForCheck();
    this.rafId = requestAnimationFrame(this.tick);
  };

  public attemptPulse(): void {
    if (!this.state?.active || this.status !== 'playing') return;
    if (this.ringScale >= 0.78 && this.ringScale <= 1.32) {
      this.nodes[this.currentIndex].attuned = true;
      this.currentIndex += 1;
      if (this.currentIndex >= this.nodes.length) {
        this.stopLoop();
        this.status = 'success';
        this.interaction.completeSpellMinigame();
        this.cdr.markForCheck();
        return;
      }
      this.ringScale = 2.0;
      this.cdr.markForCheck();
    } else {
      this.triggerFizzle();
    }
  }

  private triggerFizzle(): void {
    this.stopLoop();
    this.status = 'fizzle';
    this.cdr.markForCheck();
    // Gentle step-back instead of harsh full reset: un-attune only the previous rune if any.
    setTimeout(() => {
      if (this.state?.active && this.status === 'fizzle') {
        if (this.currentIndex > 0) {
          this.currentIndex -= 1;
          this.nodes[this.currentIndex].attuned = false;
        }
        this.ringScale = 2.0;
        this.status = 'playing';
        this.lastTime = performance.now();
        this.rafId = requestAnimationFrame(this.tick);
        this.cdr.markForCheck();
      }
    }, 900);
  }

  public acceptOffer(): void {
    this.interaction.acceptSpellOffer();
  }

  public declineOffer(): void {
    this.interaction.declineSpellOffer();
    this.status = 'idle';
  }

  public cancel(): void {
    this.stopLoop();
    this.interaction.cancelSpellMinigame();
    this.status = 'idle';
  }

  private stopLoop(): void {
    if (this.rafId !== undefined) {
      cancelAnimationFrame(this.rafId);
      this.rafId = undefined;
    }
  }
}
