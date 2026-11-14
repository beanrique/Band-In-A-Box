"""Band-in-a-Box capstone demo: GUI controls and validated channel settings.

This is a software-only prototype. It does NOT perform real-time audio DSP,
communicate with a DAC, or control the Class-A preamplifiers.
Run: python bib_gui_demo.py
"""
import json
from pathlib import Path
import tkinter as tk
from tkinter import messagebox, ttk

CONFIG_FILE = Path(__file__).with_name('bib_config.json')
DEFAULT_CHANNEL = {'eq_db': 0.0, 'chorus': False, 'delay': False, 'reverb': False}


def default_settings():
    return {str(i): DEFAULT_CHANNEL.copy() for i in range(1, 5)}


def validate_channel(item):
    if not isinstance(item, dict):
        raise ValueError('Channel data must be an object')
    value = item.get('eq_db')
    if isinstance(value, bool) or not isinstance(value, (int, float)) or not -12 <= value <= 12:
        raise ValueError('EQ gain must be between -12 and +12 dB')
    for effect in ('chorus', 'delay', 'reverb'):
        if not isinstance(item.get(effect), bool):
            raise ValueError(f'{effect.title()} must be on or off')
    return {'eq_db': float(value), **{e: item[e] for e in ('chorus','delay','reverb')}}


class Demo(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title('Band-in-a-Box | Software Code Demo')
        self.geometry('590x430')
        self.minsize(540, 410)
        self.settings = default_settings()
        self.channel = tk.StringVar(value='1')
        self.eq_input = tk.StringVar(value='0.0')
        self.effects = {name: tk.BooleanVar(value=False) for name in ('chorus', 'delay', 'reverb')}
        self.status = tk.StringVar(value='Ready — software-only prototype; no audio hardware connected')
        self._build()
        self.refresh()

    def _build(self):
        root = ttk.Frame(self, padding=20)
        root.pack(fill='both', expand=True)
        ttk.Label(root, text='Band-in-a-Box | Channel Control Prototype', font=('Arial', 15, 'bold')).pack(anchor='w', pady=(0, 6))
        ttk.Label(root, text='Process map: Receive User Input → Validate → Update Settings → Save / GUI').pack(anchor='w', pady=(0, 18))
        selector = ttk.Frame(root)
        selector.pack(anchor='w', fill='x', pady=5)
        ttk.Label(selector, text='Selected channel:').pack(side='left', padx=(0, 12))
        for number in range(1, 5):
            ttk.Radiobutton(selector, text=f'CH {number}', variable=self.channel, value=str(number), command=self.refresh).pack(side='left', padx=(0, 10))
        gain = ttk.Frame(root)
        gain.pack(fill='x', pady=(20, 9))
        ttk.Label(gain, text='EQ gain (−12 to +12 dB):').pack(side='left', padx=(0, 8))
        ttk.Entry(gain, textvariable=self.eq_input, width=12).pack(side='left')
        group = ttk.LabelFrame(root, text='Effects — independent for each channel', padding=12)
        group.pack(fill='x', pady=(8, 15))
        for name in ('chorus','delay','reverb'):
            ttk.Checkbutton(group, text=name.title(), variable=self.effects[name]).pack(side='left', padx=15)
        buttons = ttk.Frame(root)
        buttons.pack(fill='x', pady=(4, 15))
        ttk.Button(buttons, text='Apply to Selected Channel', command=self.apply).pack(side='left', padx=(0, 8))
        ttk.Button(buttons, text='Save Preset', command=self.save).pack(side='left', padx=(0, 8))
        ttk.Button(buttons, text='Load Preset', command=self.load).pack(side='left')
        self.summary = tk.Text(root, height=5, width=64, state='disabled', font=('Consolas', 10))
        self.summary.pack(fill='both', expand=True, pady=(2, 8))
        ttk.Label(root, textvariable=self.status, wraplength=540, foreground='#215e82').pack(anchor='w')

    def refresh(self):
        channel = self.settings[self.channel.get()]
        self.eq_input.set(f"{channel['eq_db']:.1f}")
        for name in self.effects:
            self.effects[name].set(channel[name])
        self.summary.configure(state='normal')
        self.summary.delete('1.0', 'end')
        for number, cfg in self.settings.items():
            effects = ', '.join(name.title() for name in self.effects if cfg[name]) or 'none'
            self.summary.insert('end', f'CH {number}: EQ {cfg["eq_db"]:+.1f} dB | Effects: {effects}\n')
        self.summary.configure(state='disabled')

    def apply(self):
        try:
            raw = self.eq_input.get().strip()
            value = float(raw)
            item = validate_channel({'eq_db': value, **{name: v.get() for name, v in self.effects.items()}})
        except (ValueError, OverflowError) as error:
            self.status.set(f'Rejected invalid input: {error}. Previous channel settings retained.')
            messagebox.showerror('Invalid DSP setting', f'{error}\nPrevious settings have been retained.')
            return
        self.settings[self.channel.get()] = item
        self.status.set(f'Applied validated settings to Channel {self.channel.get()} (configuration only; no audio DSP)')
        self.refresh()

    def save(self):
        try:
            CONFIG_FILE.write_text(json.dumps(self.settings, indent=2), encoding='utf-8')
        except OSError as error:
            messagebox.showerror('Save failed', str(error))
            return
        self.status.set(f'Saved four channel settings to {CONFIG_FILE.name}')

    def load(self):
        try:
            raw = json.loads(CONFIG_FILE.read_text(encoding='utf-8'))
            if not isinstance(raw, dict) or set(raw) != {'1', '2', '3', '4'}:
                raise ValueError('Preset must contain channels 1 through 4')
            loaded = {key: validate_channel(value) for key, value in raw.items()}
        except (OSError, ValueError, TypeError, json.JSONDecodeError) as error:
            messagebox.showerror('Load failed', f'Could not load valid preset: {error}')
            self.status.set('Preset load failed; current settings retained')
            return
        self.settings = loaded
        self.status.set(f'Loaded validated settings from {CONFIG_FILE.name}')
        self.refresh()


if __name__ == '__main__':
    Demo().mainloop()
