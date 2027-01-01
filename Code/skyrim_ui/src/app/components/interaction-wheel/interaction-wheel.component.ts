import { ChangeDetectionStrategy, Component, HostListener } from '@angular/core';
import { take } from 'rxjs/operators';
import { ClientService } from 'src/app/services/client.service';
import { GroupService } from 'src/app/services/group.service';
import { PlayerListService } from 'src/app/services/player-list.service';
import {
  InteractionService,
  InteractionWheelState,
  LocalSpellItem,
} from 'src/app/services/interaction.service';

interface DialogueOption {
  id: 'trade' | 'create_group' | 'invite_group' | 'teach' | 'close';
  label: string;
}

@Component({
  selector: 'app-interaction-wheel',
  templateUrl: './interaction-wheel.component.html',
  styleUrls: ['./interaction-wheel.component.scss'],
  changeDetection: ChangeDetectionStrategy.OnPush,
  standalone: false,
})
export class InteractionWheelComponent {
  wheel$ = this.interaction.wheel$.asObservable();
  localSpells$ = this.interaction.localSpells$.asObservable();
  showSpellPicker = false;
  selectedIndex = 0;

  readonly schoolTabs = [
    'All',
    'Destruction',
    'Restoration',
    'Alteration',
    'Illusion',
    'Conjuration',
  ];
  selectedSchool = 'All';
  spellHex = '';
  spellName = '';
  difficulty = 1;

  public filterSpells(spells: LocalSpellItem[] | null): LocalSpellItem[] {
    if (!spells) return [];
    if (this.selectedSchool === 'All') return spells;
    return spells.filter(s => s.school === this.selectedSchool);
  }

  public setSchoolTab(tab: string): void {
    this.selectedSchool = tab;
  }

  constructor(
    private readonly interaction: InteractionService,
    private readonly groupService: GroupService,
    private readonly clientService: ClientService,
    private readonly playerListService: PlayerListService,
  ) {}

  public getTargetDisplayName(wheel: InteractionWheelState): string {
    const raw = (wheel.targetName || '').trim();
    if (raw) {
      return raw;
    }
    const serverName = this.playerListService
      .getPlayerById(wheel.targetPlayerId)
      ?.name?.trim();
    if (serverName) {
      return serverName;
    }
    return `Prisoner (${wheel.targetPlayerId})`;
  }

  public getOptions(wheel: InteractionWheelState): DialogueOption[] {
    const options: DialogueOption[] = [{ id: 'trade', label: 'Trade' }];

    const group = this.groupService.group.getValue();
    const isInGroup = !!group?.isEnabled;
    const members = group?.members ?? [];
    const targetInGroup = members.includes(wheel.targetPlayerId);
    const localPlayerId = this.clientService.localPlayerId;
    const isLeader = !group?.owner || group.owner === localPlayerId;

    if (!isInGroup) {
      options.push({ id: 'create_group', label: 'Create Group With' });
    } else if (isLeader && !targetInGroup) {
      options.push({ id: 'invite_group', label: 'Invite to Group' });
    }

    options.push({ id: 'teach', label: 'Teach Magic' });
    options.push({ id: 'close', label: 'Never mind' });

    if (this.selectedIndex >= options.length) {
      this.selectedIndex = 0;
    }
    return options;
  }

  public executeOption(opt: DialogueOption, wheel: InteractionWheelState): void {
    switch (opt.id) {
      case 'trade':
        this.openTrade(wheel.targetPlayerId);
        break;
      case 'create_group':
        this.createGroupWith(wheel.targetPlayerId);
        break;
      case 'invite_group':
        this.inviteToGroup(wheel.targetPlayerId);
        break;
      case 'teach':
        this.toggleSpellPicker();
        break;
      case 'close':
        this.close();
        break;
    }
  }

  @HostListener('window:keydown', ['$event'])
  public onKeyDown(event: KeyboardEvent): void {
    const wheel = this.interaction.wheel$.getValue();
    if (!wheel?.visible) {
      return;
    }

    if (this.showSpellPicker) {
      if (event.key === 'Escape' || event.key === 'Tab') {
        event.preventDefault();
        this.showSpellPicker = false;
      }
      return;
    }

    const options = this.getOptions(wheel);
    if (event.key === 'ArrowDown' || event.key === 's' || event.key === 'S') {
      event.preventDefault();
      this.selectedIndex = (this.selectedIndex + 1) % options.length;
    } else if (event.key === 'ArrowUp' || event.key === 'w' || event.key === 'W') {
      event.preventDefault();
      this.selectedIndex = (this.selectedIndex - 1 + options.length) % options.length;
    } else if (event.key === 'Enter' || event.key === 'e' || event.key === 'E') {
      event.preventDefault();
      this.executeOption(options[this.selectedIndex], wheel);
    } else if (event.key === 'Escape' || event.key === 'Tab') {
      event.preventDefault();
      this.close();
    }
  }

  public openTrade(targetPlayerId: number): void {
    this.showSpellPicker = false;
    this.interaction.requestTrade(targetPlayerId);
  }

  public createGroupWith(targetPlayerId: number): void {
    this.showSpellPicker = false;
    const sub = this.clientService.partyInfoChange
      .pipe(take(1))
      .subscribe(() => this.groupService.invite(targetPlayerId));
    setTimeout(() => sub.unsubscribe(), 5000);
    this.groupService.launch();
    this.close();
  }

  public inviteToGroup(targetPlayerId: number): void {
    this.showSpellPicker = false;
    this.groupService.invite(targetPlayerId);
    this.close();
  }

  public splitLabelLines(label: string): string[] {
    if (label.toLowerCase() === 'create group with') {
      return ['CREATE', 'GROUP'];
    }
    if (label.toLowerCase() === 'invite to group') {
      return ['INVITE TO', 'GROUP'];
    }
    if (label.toLowerCase() === 'never mind') {
      return ['NEVER', 'MIND'];
    }
    return [label];
  }

  public toggleSpellPicker(): void {
    this.showSpellPicker = !this.showSpellPicker;
    if (this.showSpellPicker) {
      skyrimtogether.requestLocalSpells();
    }
  }

  public selectPreset(p: LocalSpellItem): void {
    this.spellHex = p.hex;
    this.spellName = p.name;
    this.difficulty = p.difficulty;
  }

  public sendTeach(targetPlayerId: number): void {
    const hex = this.spellHex.trim().replace(/^0x/i, '').toUpperCase();
    if (!hex) return;
    const known = this.interaction.localSpells$.getValue();
    const matched = known.find(s => s.hex.toUpperCase() === hex);
    if (!matched) return;
    this.showSpellPicker = false;
    this.interaction.offerSpell(
      targetPlayerId,
      matched.hex,
      matched.name,
      matched.difficulty,
    );
  }

  public close(): void {
    this.showSpellPicker = false;
    this.selectedIndex = 0;
    this.interaction.closeWheel();
  }
}
