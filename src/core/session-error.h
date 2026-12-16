#pragma once

#include <optional>
#include <string_view>

namespace rts {

enum class SessionError {
	None,
	ConnectFailed,
	AuthFailed,
	ApiKeyExpired,
	KeywordsRejected,
	SessionRejected,
	ApiError,
	AudioSourceMissing,
	ConnectionLost,
	Internal
};

// WebSocket の接続後にも認証エラーが届く。直ちに停止せず切断を待つ場合は nullopt を返す。
inline std::optional<SessionError> fatal_session_error(std::string_view code, std::string_view param,
						       bool session_updated)
{
	if (code == "expired_secret_key")
		return SessionError::ApiKeyExpired;
	if (code == "invalid_api_key")
		return SessionError::AuthFailed;
	if (session_updated)
		return std::nullopt;

	// 語句の配列やその要素が明示されたときだけ、語句の確認を案内する。
	const auto field = param.substr(0, param.find('['));
	if (field == "session.audio.input.transcription.keywords" || field == "keywords")
		return SessionError::KeywordsRejected;
	return SessionError::SessionRejected;
}

} // namespace rts
