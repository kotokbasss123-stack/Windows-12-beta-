use std::collections::{HashMap, HashSet};

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Capability {
    FilesystemRead,
    FilesystemWrite,
    Network,
    Camera,
    Microphone,
    Location,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Verdict {
    Allow,
    Deny,
    AskOnce,
}

#[derive(Debug, Clone)]
pub struct AppProfile {
    pub app_id: String,
    pub granted: HashSet<Capability>,
}

#[derive(Debug, Default)]
pub struct PrivacyPolicy {
    telemetry_enabled: bool,
    ads_in_start: bool,
    forced_updates: bool,
}

impl PrivacyPolicy {
    pub fn privacy_by_default() -> Self {
        Self {
            telemetry_enabled: false,
            ads_in_start: false,
            forced_updates: false,
        }
    }

    pub fn telemetry_enabled(&self) -> bool {
        self.telemetry_enabled
    }

    pub fn enable_telemetry(&mut self) -> Result<(), &'static str> {
        Err("telemetry is disabled by system policy and cannot be enabled")
    }
}

#[derive(Debug, Default)]
pub struct Sandbox {
    apps: HashMap<String, AppProfile>,
}

impl Sandbox {
    pub fn new() -> Self {
        Self::default()
    }

    pub fn register(&mut self, app_id: &str, granted: &[Capability]) {
        self.apps.insert(
            app_id.to_string(),
            AppProfile {
                app_id: app_id.to_string(),
                granted: granted.iter().copied().collect(),
            },
        );
    }

    pub fn check(&self, app_id: &str, cap: Capability) -> Verdict {
        match self.apps.get(app_id) {
            Some(profile) if profile.granted.contains(&cap) => Verdict::Allow,
            Some(_) => Verdict::AskOnce,
            None => Verdict::AskOnce,
        }
    }

    pub fn grant(&mut self, app_id: &str, cap: Capability) {
        if let Some(profile) = self.apps.get_mut(app_id) {
            profile.granted.insert(cap);
        }
    }

    pub fn revoke(&mut self, app_id: &str, cap: Capability) {
        if let Some(profile) = self.apps.get_mut(app_id) {
            profile.granted.remove(&cap);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn telemetry_cannot_be_enabled() {
        let mut policy = PrivacyPolicy::privacy_by_default();
        assert!(!policy.telemetry_enabled());
        assert!(policy.enable_telemetry().is_err());
        assert!(!policy.telemetry_enabled());
    }

    #[test]
    fn sandbox_asks_once_for_ungranted_capability() {
        let mut sandbox = Sandbox::new();
        sandbox.register("editor", &[Capability::FilesystemRead]);
        assert_eq!(sandbox.check("editor", Capability::FilesystemRead), Verdict::Allow);
        assert_eq!(sandbox.check("editor", Capability::Camera), Verdict::AskOnce);

        sandbox.grant("editor", Capability::Camera);
        assert_eq!(sandbox.check("editor", Capability::Camera), Verdict::Allow);

        sandbox.revoke("editor", Capability::Camera);
        assert_eq!(sandbox.check("editor", Capability::Camera), Verdict::AskOnce);
    }

    #[test]
    fn unknown_app_is_asked_once_not_denied() {
        let sandbox = Sandbox::new();
        assert_eq!(sandbox.check("unknown", Capability::Network), Verdict::AskOnce);
    }
}
