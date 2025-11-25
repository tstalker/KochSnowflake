#include "wtaPolygon.hpp"

constexpr auto Level(4u);
constexpr auto Margin(20l);

void SubdivideSegment(wta::Polygon_t& points, const wta::Point_t& pa, const wta::Point_t& pb, UINT level)
{
	if(level)
	{
		const auto pc(pb - pa);
		constexpr auto scale(3.);
		const auto pd(pc / scale);
		const auto p1(pa + pd);
		const auto p2(p1 + pd);
		const auto angle(pc.atan2() - std::numbers::pi / scale);
		const auto length(pc.hypot() / scale);
		const wta::Point_t fna(std::cos(angle), std::sin(angle));
		const auto p3(fna * length);
		const auto p4(p1 + p3);

		SubdivideSegment(points, pa, p1, level - 1);
		SubdivideSegment(points, p1, p4, level - 1);
		SubdivideSegment(points, p4, p2, level - 1);
		SubdivideSegment(points, p2, pb, level - 1);
	}
	else
	{
		points.push_back(pa);
	}
}

auto GenerateKochSnowflake(const RECT& rc)
-> std::vector<POINT>
{
	const wta::iPoint_t LeftTop(rc.left, rc.top);
	const wta::Point_t fLeftTop(LeftTop);
	const wta::iPoint_t RightBottom(rc.right, rc.bottom);
	auto dimensions(RightBottom - LeftTop);
	dimensions -= 4 * Margin;
	wta::Point_t fdimensions(dimensions);
	const auto size(fdimensions.min());
	fdimensions /= 1.9;
	const auto center(fLeftTop + fdimensions);
	const auto radius(size / std::numbers::sqrt3);
	constexpr auto offsetAngle(-std::numbers::pi / 2.);
	wta::Polygon_t vertices;
	constexpr auto parts(3ull);

	for(std::size_t i{}; i < parts; ++i)
	{
		const auto angle(offsetAngle + 2. * std::numbers::pi * i / 3.);
		const wta::Point_t fna(std::cos(angle), std::sin(angle));
		const auto pa(fna * radius);
		const auto pb(center + pa);
		vertices.push_back(pb);
	}

	wta::Polygon_t result;

	for(std::size_t i{}; i < parts; ++i)
	{
		SubdivideSegment(result, vertices[i], vertices[(i + 1) % parts], Level);
	}

	result.push_back(vertices.front());
	std::vector<POINT> poly;

	for(const auto& p : result)
	{
		poly.push_back(p.getPOINT());
	}

	return poly;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch(msg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	case WM_KEYDOWN:
		if(wParam == VK_ESCAPE)
		{
			PostMessageW(hwnd, WM_CLOSE, wParam, lParam);
		}
		break;

	case WM_PAINT:
	{
		PAINTSTRUCT ps{};
		auto hdc(BeginPaint(hwnd, &ps));

		RECT rc{};
		GetClientRect(hwnd, &rc);

		auto brush(static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
		FillRect(hdc, &rc, brush);

		auto pen(GetStockObject(WHITE_PEN));
		SelectObject(hdc, pen);

		const auto points(GenerateKochSnowflake(rc));
		Polyline(hdc, points.data(), static_cast<int>(points.size()));

		EndPaint(hwnd, &ps);
		break;
	}

	case WM_SIZE:
		InvalidateRect(hwnd, nullptr, TRUE);
		break;

	default:
		return DefWindowProcW(hwnd, msg, wParam, lParam);
	}

	return 0;
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
	const WNDCLASSEXW wc
	{
		.cbSize{sizeof(WNDCLASSEXW)},
		.style{CS_HREDRAW | CS_VREDRAW},
		.lpfnWndProc{WindowProc},
		.cbClsExtra{},
		.cbWndExtra{},
		.hInstance{hInstance},
		.hIcon{LoadIconW(nullptr, IDI_APPLICATION)},
		.hCursor{LoadCursorW(nullptr, IDC_ARROW)},
		.hbrBackground{static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))},
		.lpszMenuName{nullptr},
		.lpszClassName{L"KochSnowflakeClass"},
		.hIconSm{}
	};

	if(!RegisterClassExW(&wc))
	{
		return EXIT_FAILURE;
	}

	const wta::iPoint_t dimensions(900, 1000);
	auto hwnd(CreateWindowExW(0, wc.lpszClassName, L"Koch Snowflake", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		dimensions.getx(), dimensions.gety(), nullptr, nullptr, hInstance, nullptr));

	if(!hwnd)
	{
		return EXIT_FAILURE;
	}

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);

	MSG msg{};

	while(GetMessageW(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	return static_cast<int>(msg.wParam);
}
