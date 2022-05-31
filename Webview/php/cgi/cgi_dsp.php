<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "startup":
			$ret = ppython("dsp::startup");
			echo $ret;
			break;
		case "state":
			$ret = ppython("dsp::state");
			echo $ret;
			break;
		case "set_api":
			$cmdword 		= $_GET['cmdword'];
			$params_str 	= $_GET['params_str'];
			$position_str 		= $_GET['position_str'];
			$params_type_str 	= $_GET['params_type_str'];
			$cmd 				= $_GET['cmd'];
			$params_multiply_factor_str = $_GET['params_multiply_factor_str'];

			$ret = ppython("dsp::set_api", $cmdword, $params_str, $position_str, $params_type_str, $cmd, $params_multiply_factor_str);
			
			echo $ret;
			break;

		// some commands ...
		case "set_btn_ber":
			$ret = ppython("dsp::set_btn_ber");
			echo $ret;
			break;

		case "set_btn_PRBS_ber":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::btn_PRBS_ber", $p1);
			echo $ret;
			break;

		case "set_btn_PreFECber":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::btn_PreFECber", $p1);
			echo $ret;
			break;

		case "set_btn_GetHostUnframedTestPatternCheckerStatistics":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::btn_GetHostUnframedTestPatternCheckerStatistics", $p1);
			echo $ret;
			break;

		case "get_line_ingress_status":
			$ret = ppython("dsp::get_line_ingress_status");
			echo $ret;
			break;

		case "SetPcsTestPatternGeneratorConfig":
			$ret = ppython("dsp::SetPcsTestPatternGeneratorConfig");
			echo $ret;
			break;

		case "SetPcsTestPatternCheckerConfig":
			$ret = ppython("dsp::SetPcsTestPatternCheckerConfig");
			echo $ret;
			break;
			
		case "SetCoreCfecTestPatternGeneratorConfig":
			$ret = ppython("dsp::SetCoreCfecTestPatternGeneratorConfig");
			echo $ret;
			break;

		case "SetCoreCfecTestPatternCheckerConfig":
			$ret = ppython("dsp::SetCoreCfecTestPatternCheckerConfig");
			echo $ret;
			break;
		
		case "get_PcsTestPatternCheckerStatistics":
			$ret = ppython("dsp::get_PcsTestPatternCheckerStatistics");
			echo $ret;
			break;

		case "get_CoreCfecTestPatternCheckerCounters":
			$ret = ppython("dsp::get_CoreCfecTestPatternCheckerCounters");
			echo $ret;
			break;

		case "get_FawErrorStatistics":
			$ret = ppython("dsp::get_FawErrorStatistics");
			echo $ret;
			break;			

		case "RunDiagnosticUnitCapture":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::RunDiagnosticUnitCapture", $p1);
			echo $ret;
			break;

		case "get_diagnostic_unit_capture_data":
			$ret = ppython("dsp::get_diagnostic_unit_capture_data");
			echo $ret;
			break;		

		case "GetLineOpticalChannelMonitorsItem":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::GetLineOpticalChannelMonitorsItem", $p1);
			echo $ret;
			break;

		case "get_transceiver_mode":
			$ret = ppython("dsp::get_transceiver_mode");
			echo $ret;
			break;	

		case "get_ism_status":
			$ret = ppython("dsp::get_ism_status");
			echo $ret;
			break;	

		case "get_DiagnosticUnitCaptureData":
			$ret = ppython("dsp::get_DiagnosticUnitCaptureData");
			echo $ret;
			break;	

		case "get_GetTemperature":
			$p1 		= $_GET['p1'];
			$p2 		= $_GET['p2'];
			$p3 		= $_GET['p3'];
			$p4 		= $_GET['p4'];
			$ret = ppython("dsp::get_GetTemperature", $p1, $p2, $p3, $p4);
			echo $ret;
			break;

		case "GetTemperature":
			$p1 		= $_GET['p1'];
			$p2 		= $_GET['p2'];
			$p3 		= $_GET['p3'];
			$p4 		= $_GET['p4'];
			$ret = ppython("dsp::GetTemperature", $p1, $p2, $p3, $p4);
			echo $ret;
			break;

		case "get_ReadLinePowerSupply":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::get_ReadLinePowerSupply", $p1);
			echo $ret;
			break;

		case "SetLineIngressSkew":
			$p1 		= $_GET['p1'];
			$p2 		= $_GET['p2'];
			$ret = ppython("dsp::SetLineIngressSkew", $p1, $p2);
			echo $ret;
			break;

		case "GetLineIngressSkew":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::GetLineIngressSkew", $p1);
			echo $ret;
			break;

		case "SetLineEgressHighSrPreEmphasis":
			$p1 		= $_GET['p1'];
			$p2 		= $_GET['p2'];
			$p3 		= $_GET['p3'];
			$ret = ppython("dsp::SetLineEgressHighSrPreEmphasis", $p1, $p2, $p3);
			echo $ret;
			break;

		case "GetLineEgressHighSrPreEmphasis":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::GetLineEgressHighSrPreEmphasis", $p1);
			echo $ret;
			break;

		case "SetLineEgressLaneMute":
			$p1 		= $_GET['p1'];
			$p2 		= $_GET['p2'];
			$ret = ppython("dsp::SetLineEgressLaneMute", $p1, $p2);
			echo $ret;
			break;

		case "GetLineEgressLaneMute":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::GetLineEgressLaneMute", $p1);
			echo $ret;
			break;

		case "SetLineIngressAgcConfig":
			$p1 		= $_GET['p1'];
			$p2 		= $_GET['p2'];
			$p3 		= $_GET['p3'];
			$p4 		= $_GET['p4'];
			$p5 		= $_GET['p5'];
			$p6 		= $_GET['p6'];
			$ret = ppython("dsp::SetLineIngressAgcConfig", $p1, $p2, $p3, $p4, $p5, $p6);
			echo $ret;
			break;

		case "GetLineIngressAgcConfig":
			$p1 		= $_GET['p1'];
			$ret = ppython("dsp::GetLineIngressAgcConfig", $p1);
			echo $ret;
			break;

		case "GetLineOpticalChannelMonitorsAll":
			$ret = ppython("dsp::GetLineOpticalChannelMonitorsAll");
			echo $ret;
			break;
			

		case "CheckHostPowerSupply":
			$ret = ppython("dsp::CheckHostPowerSupply");
			echo $ret;
			break;


		default:
			echo "null";
	}

?>