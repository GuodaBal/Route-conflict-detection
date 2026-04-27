include $(TOPDIR)/rules.mk

PKG_NAME:=subnet_conflict_detection
PKG_RELEASE:=1
PKG_VERSION:=1.0.0

include $(INCLUDE_DIR)/package.mk

define Package/subnet_conflict_detection
	CATEGORY:=Base system
	TITLE:=subnet_conflict_detection
	DEPENDS:=+libubus +libubox +libblobmsg-json
	PKG_BUILD_DEPENDS:=argp-standalone
endef

define Package/subnet_conflict_detection/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/subnet_conflict_detection $(1)/usr/bin
endef

$(eval $(call BuildPackage,subnet_conflict_detection))
