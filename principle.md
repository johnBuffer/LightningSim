# Lightning: the main physical stages

## 1. Charge separation inside the cloud

Collisions between ice crystals, graupel, and supercooled water transfer charge.
Updrafts and gravity then separate the particles. A common arrangement has positive
charge near the cloud top and negative charge near its base, although real clouds
can have a more complicated charge structure.

The resulting charge density $\rho_q$ determines the electric potential $\phi$:

$$
\nabla \cdot (\epsilon \nabla \phi) = -\rho_q
$$

and the electric field is:

$$
\mathbf E = -\nabla \phi
$$

## 2. Electrostatic induction at the ground

Negative charge near the cloud base repels mobile electrons in the ground. The
surface below the cloud therefore acquires an induced positive charge. The Earth
acts as a large charge reservoir; no direct cloud-to-ground contact is required.

## 3. Electrical breakdown and streamer formation

Air normally contains a small number of free electrons. A sufficiently strong
electric field accelerates them. Their collisions with molecules can release more
electrons, producing an electron avalanche and increasing the local conductivity.

A simplified breakdown rule is:

$$
|\mathbf E| > E_{\mathrm{breakdown}}
$$

The effective threshold depends on pressure, humidity, geometry, and the presence
of existing ions. It can be lower near sharp conductive tips because the local
electric field is enhanced there.

## 4. Stepped-leader propagation

Ionized regions develop into a hot, partially conducting leader channel. The
electric field is concentrated at its tips, so breakdown continues mostly forward
from those tips rather than uniformly in every direction. Small fluctuations in
the air and field make the growth stochastic and produce branching.

As a reduced growth model, the probability of extending into a nearby location
can be made proportional to:

$$
P_{\mathrm{growth}} \propto
\max(0, |\mathbf E| - E_{\mathrm{threshold}})^\eta
$$

where $\eta$ controls how strongly growth favors high-field regions. After every
extension, the new conductive geometry changes $\phi$ and $\mathbf E$, so the
field must be recomputed.

## 5. Attachment to an upward streamer

As the descending leader approaches the ground, its electric field becomes strong
enough to launch positive streamers from the ground, trees, and buildings. One of
these streamers connects with the leader, completing a conducting path between the
cloud and ground.

## 6. Return stroke and charge transfer

The connection allows a large current pulse to travel through the channel. The
bright return-stroke front propagates upward from the attachment point, even
though electron motion and conventional-current direction must be distinguished.

Current and transferred charge are related by:

$$
I = \frac{dq}{dt},
\qquad
Q_{\mathrm{transferred}} = \int I(t)\,dt
$$

For a reduced electrical model, a channel segment may obey:

$$
I = \frac{\Delta V}{R}
$$

where both $R$ and the voltage difference $\Delta V$ can change rapidly.

## 7. Joule heating, plasma, and light

Electrical resistance converts part of the current's energy into heat:

$$
P_{\mathrm{heat}} = IV = I^2R
$$

Thus brightness is not determined by transferred charge alone. A short,
high-current pulse can heat the channel much more intensely than the same charge
transferred slowly.

For a channel segment, a simplified thermal balance is:

$$
m c_p \frac{dT}{dt}
= I^2R - P_{\mathrm{radiation}} - P_{\mathrm{expansion}}
  - P_{\mathrm{conduction}}
$$

The return stroke can heat the channel to temperatures of order $30{,}000\ \mathrm K$.
At high temperature and ionization, the channel is plasma. Excited atoms, ions,
and molecules emit spectral radiation, while the hot dense channel also emits a
strong continuum. The visible flash should therefore be derived from temperature,
ionization, and radiated power rather than directly from charge.

## 8. Cooling, fading, and possible subsequent strokes

After the current pulse, the electric field is reduced and the channel expands
and cools. Electrons recombine with ions or attach to molecules, so conductivity
falls and the light fades.

A minimal conductivity-decay model is:

$$
\frac{d\sigma}{dt}
= S_{\mathrm{ionization}}(T, |\mathbf E|)
  - \frac{\sigma}{\tau_{\mathrm{decay}}}
$$

Charge elsewhere in the cloud may then feed another leader through the remaining
warm channel, producing multiple strokes in one visible flash.

## Causal chain for the simulation

$$
\text{charge distribution}
\rightarrow \text{electric field}
\rightarrow \text{breakdown}
\rightarrow \text{conductive leader}
\rightarrow \text{attachment}
\rightarrow \text{current}
\rightarrow \text{Joule heating}
\rightarrow \text{plasma radiation}
\rightarrow \text{cooling and recombination}
$$
