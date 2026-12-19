# How EDAtmosphere builds a sky

The following equations describe Preview 7 of the mod. Frontier supplies journal and status data and renders the scene. The mod combines those inputs with atmospheric estimates and procedural weather. Local humidity, ground conditions and winds are uncertain.

## From Scan to a vertical profile

The journal reader checks the body name, system address when available and a radius difference below 4 m. It normalizes identified gas fractions totalling 99–101%. Unknown or duplicate species invalidate the mixture. The general sky can fall back to the atmosphere class. Dust and water precipitation require a usable Scan.

Assume ideal mixing with mole fractions xᵢ, pressure p in Pa, temperature T in K, acceleration g in m/s² and molar mass M in kg/mol. The gas constant R is 8.314462618 J/(mol K).

| Quantity | Expression | Unit |
|---|---|---|
| Mean molar mass | Σ xᵢ Mᵢ | kg/mol |
| Density | pM/(RT) | kg/m³ |
| Local scale height | RT/(Mg) | m |
| Hydrostatic column mass | p/g | kg/m² |

The profile in `src/physics_profile.h` integrates dp/dz = −ρg at constant g. The prescribed lapse rate Γ = 0.6gM/(3.5R) in K/m gives T = T₀ − Γz and p = p₀(T/T₀)^(gM/(RΓ)). At 65% of the surface temperature the profile switches to an isothermal exponential tail. The lapse rate and the fallback uniform bulk density of 3500 kg/m³ are assumptions. [NASA PSG](https://psg.gsfc.nasa.gov/helpatm.php) · [NIST Chemistry WebBook](https://webbook.nist.gov/chemistry/)

## Cloud decks and weather

In legacy mode, at one and three scale heights the renderer uses the largest supported value of clamp(xᵢ p/p_sat − 0.5, 0, 1) to adjust cloud coverage. The Antoine fit is log₁₀(p_sat/10⁵ Pa) = A − B/(T+C). The supported ranges are 154.26–195.89 K for solid CO₂, 90.99–189.99 K for methane and 195–371.5 K for ammonia, switching ammonia fits at 239.6 K. Ice follows Murphy and Koop. Unsupported phases contribute no estimate. [CO₂](https://webbook.nist.gov/cgi/cbook.cgi?ID=C124389&Mask=4) · [CH₄](https://webbook.nist.gov/cgi/cbook.cgi?ID=C74828&Mask=4) · [NH₃](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7664417&Mask=4) · [Ice](https://doi.org/10.1256/qj.04.94)

The characteristic scale L = √(RT/M)/f in metres uses f = 2(2π/P) sin 45° with rotation period P in seconds and class-based T and M. The planet radius divided by L controls the size of weather structures. The evolving fronts, wind, vortices and two cloud decks are procedural. The model omits moisture conservation and numerical weather forecasting. [Rossby radius](https://glossary.ametsoc.org/wiki/external-rossby-radius-of-deformation/) · [Front climatology](https://doi.org/10.1029/2010GL046451) · [Precipitation bands](https://doi.org/10.1175/MWR-D-13-00343.1)

## Light and valley fog

Molecular scattering uses an approximate λ⁻⁴ dependence and a mixture estimate at 532 nm. CO₂, CH₄, O₂ and helium have separate estimates. Other gases use oxygen as a proxy. Colours and intensities are calibrated for the existing sky. Absorption lines and full multiple scattering are outside the model. [He et al., 2021](https://acp.copernicus.org/articles/21/14927/2021/)

Cold-air pooling can trap moisture and aerosols. The shader estimates local relief from twelve pairs of visible depth samples. For displacement Δ, local radial unit vector n and radial distance r, the height difference is approximately n·Δ + (|Δ|² − (n·Δ)²)/(2r) in metres when |Δ| ≪ r. It uses the lower of two positive rises, with a default layer cap of 120 m. Occlusion, buildings and camera movement can change the inferred depression. [Valley observations](https://journals.ametsoc.org/view/journals/apme/46/8/jam2517.1.xml) · [Aerosol layers](https://journals.ametsoc.org/view/journals/apme/54/4/jamc-d-14-0115.1.xml)

The chosen vertical shape is 1 − 3u² + 2u³ for relative height u between 0 and 1. Its analytically integrated path gives optical depth τ and opacity 1 − exp(−τ). The base extinction coefficient is 0.00145 m⁻¹. A water saturation ratio from 0.75 to 1 adds up to 45% to the aerosol term. The Henyey–Greenstein factor (1−g²)/(1+g²−2g cos θ)^1.5 uses g = 0.58. These parameters, the 72% opacity cap and drift at 12% of the low cloud wind are visual choices. [Extinction](https://acp.copernicus.org/articles/26/1809/2026/index.html) · [Phase functions](https://www.pbr-book.org/4ed/Volume_Scattering/Phase_Functions)

## Dust and precipitation

For loose grains the threshold friction velocity is √(0.0123(ρₛgd + γ/d)/ρ) in m/s. Grain density ρₛ = 2650 kg/m³ and diameter d = 100 µm are scenario values, γ = 0.0003 kg/s². Above threshold uₜ, the fraction 1 − (uₜ/u*)² scales the visual effect. The default u* = 1.2 m/s is supplied in the INI. Six segments sample extinction over up to 18 km. Grain availability, deposition and rarefied flow remain uncertain. [Shao & Lu, equation 24](https://doi.org/10.1029/2000JD900304)

Water partial pressure is x_water p. Over ice, the mod uses Murphy and Koop for 110 < T < 273.16 K. Over liquid water it uses the Wagner–Pruss saturation equation from 273.16 through 373.15 K. At 310 K saturation is about 6231 Pa. A visual gain rises from 0 at 85% saturation to full strength at saturation, subject to sufficient total pressure and local cloud cover. A 1 mm drop uses a terrestrial animation reference of 4 m/s. Ice uses 0.3√((g/9.80665) × 1.2/ρ) m/s clamped to 0.05–8 m/s. Ammonia and methane snow use class estimates. Evaporation, mixed phases and precipitation rates remain unresolved. [Wagner & Pruss, equation 1](https://srd.nist.gov/jpcrdreprint/1.555926.pdf#page=5) · [Drop velocity](https://journals.ametsoc.org/view/journals/atot/39/3/JTECH-D-21-0049.1.xml) · [Drag](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/drag-equation/)

## Aurora and glide

Auroral colours draw on emission wavelengths such as oxygen at 557.7 and 630 nm. Field presence, dipole tilt and activity are illustrative. Glide glow uses recent status fixes to estimate descent speed, a cubic brightness response and an altitude fade over 2500 m. The output controls light. True airspeed, nose geometry and heat transfer are unknown. [NOAA](https://www.spaceweather.gov/phenomena/aurora) · [NIST spectral lines](https://physics.nist.gov/PhysRefData/ASD/lines_form.html) · [Sutton & Graves](https://ntrs.nasa.gov/citations/19720003329)

## Cloud layers and intracloud flashes · Preview 5

At scan time, sample z = b + h d, with lower deck base b and thickness d in metres. The lower samples use h = 0.1, 0.3, 0.5, 0.7, 0.9 and the upper samples use 1.4, 1.6, 1.8. With vertically constant mole fractions take the maximum of clamp(xᵢ p / p_sat − 0.5, 0, 1) across supported H₂O, CO₂, NH₃ and CH₄ curves per level. Scale lower coverage and upper opacity by 0.65 + 0.35 times the respective layer mean. A layer with no supported curve retains its legacy estimate. These weights are visual choices.

Collisions of ice crystals and graupel in supercooled water motivate a proxy for electrification. At least one lower sample must fall between 243.15 and 273.15 K and reach saturation over both ice and supercooled liquid water (Murphy & Koop equations 7 and 10, Pa). The weight fades across 8 K at each edge. Local convection, charge and condensate mass are unknown.

Multiple scattering diffuses light in a cloud. A wind-relative mask and existing cloud opacity localize the glow. One potential pulse per 12 s window, a 0.09 s rise, a 0.45 s decay, colour and temperature thresholds are rendering choices. No charge transport, ground strikes or thunder are simulated.

[Механизм электризации / NWS](https://www.weather.gov/safety/lightning-science-electrification) · [Murphy & Koop, 2005, Eq. 10](https://doi.org/10.1256/qj.04.94) · [GOES-R Data Book, §4](https://www.ospo.noaa.gov/resources/documents/GOES-RSeriesDataBook.pdf#page=58)

## Visible rain · Preview 6

The renderer samples seven distances from 0.92 to 19 m. Streak length uses the transverse relative velocity in m/s and a nominal exposure of 1/110 s. Width is limited by the pixel footprint. Falling motion and wind use the same local axes as the snow system.

A distant veil has opacity 0.42 × (1 − exp(−0.0016 × I × d)), with dimensionless intensity I and view distance d capped at 1500 m. The extinction scale of 0.0016 m⁻¹ and sample distances are visual choices. There is no conversion to a rainfall rate.

[Garg & Nayar, Photorealistic Rendering of Rain Streaks](https://cave.cs.columbia.edu/Statics/publications/pdfs/Garg_TOG06.pdf)

## Weather audio · Preview 7

Rain combines broadband noise and random short impacts. Ice uses sparser, shorter impulses. Low-pass noise with slowly varying amplitude represents wind. Density, approximate drift and altitude inform the mix. Audio uses estimated cloud coverage for the layer.

Ships, fighters and SRVs filter exterior noise and add a separate damped resonance for hits on the cabin. The coefficients are rendering choices. Hull materials and surface acoustics are unknown. The rendering thread submits levels, and the state thread produces and queues mono audio at 24 kHz.

[Rain impact acoustics](https://doi.org/10.1016/j.expthermflusci.2020.110138) · [Wind noise spectra](https://pubs.aip.org/asa/jel/article/1/6/063602/219610/Automatic-classification-and-reduction-of-wind)
