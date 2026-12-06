# Verified source data and portable collision implementation
Input JAR SHA256 e8029554e4056da805edd4a86b99fc872c9ec4e6b4d2e7658a4184a6f8754e43 checked locally.
javap -v -p Animations: bootstrap methods 124,125,126 map sword_auto1,2,3 to lambda$build$132,133,134.
javap -p -c BasicAttackAnimation, AttackAnimation and AttackAnimation$Phase confirm argument mapping.
Source seconds (blend, antic, preDelay, contact, recovery, duration): 0.1/0/0/0.1/0.4/0.6; 0.1/0.05/0.05/0.15/0.4/0.6; 0.1/0.05/0.05/0.15/0.6/0.6. Basis attack speed 1.6 on all. Actual speed scaling, input rules and link phase must still be ported.
ColliderPreset.SWORD defines 3 samples, half-extents (0.4,0.4,0.7) and local center (0,0,-0.35). MultiCollider.updateAndSelectCollideEntity samples at equally spaced pose times; count max(3,round((3+extra)*speed)). Portable SAT collision accepts verified joint samples and ordered eligible targets; target sorting, Java predicate equivalence, transforms, native damage and actual world sampling still outstanding. No playable build. No existing prototype timings were replaced prematurely.
